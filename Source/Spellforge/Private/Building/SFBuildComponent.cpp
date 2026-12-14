// SpellForge - composant de construction du joueur (sf-06).

#include "Building/SFBuildComponent.h"

#include "Building/SFBuildMath.h"
#include "Building/SFBuildable.h"
#include "Components/StaticMeshComponent.h"
#include "Core/SFCollision.h"
#include "Core/SFGameplayTags.h"
#include "Core/SFProgressionSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputAction.h"
#include "InputMappingContext.h"

#if !UE_BUILD_SHIPPING
namespace
{
	/**
	 * Commande de test : accorde une amélioration de construction sans passer par la boutique.
	 * @param World  Monde courant.
	 * @param Tag    Amélioration à accorder (elle est enregistrée dans la sauvegarde).
	 */
	void SFUnlockBuildUpgrade(UWorld* World, const FGameplayTag& Tag)
	{
		const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
		if (USFProgressionSubsystem* Progression = GameInstance ? GameInstance->GetSubsystem<USFProgressionSubsystem>() : nullptr)
		{
			Progression->SetUpgradeLevel(Tag, 1);
		}
	}

	FAutoConsoleCommandWithWorld SFUnlockGridCommand(TEXT("sf.Build.UnlockGrid"), TEXT("Accorde Upgrade.Build.Grid."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World) { SFUnlockBuildUpgrade(World, SFGameplayTags::Upgrade_Build_Grid); }));

	FAutoConsoleCommandWithWorld SFUnlockStabilizationCommand(TEXT("sf.Build.UnlockStabilization"), TEXT("Accorde Upgrade.Build.Stabilization."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World) { SFUnlockBuildUpgrade(World, SFGameplayTags::Upgrade_Build_Stabilization); }));
}
#endif

USFBuildComponent::USFBuildComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void USFBuildComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	TryBindInput();
	UpdatePreview();
}

void USFBuildComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearPreview();
	if (InputSubsystem.IsValid() && BuildMappingContext)
	{
		InputSubsystem->RemoveMappingContext(BuildMappingContext);
	}
	Super::EndPlay(EndPlayReason);
}

void USFBuildComponent::TryBindInput()
{
	if (BuildMappingContext)
	{
		return;
	}
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* Controller = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	UEnhancedInputComponent* Input = Controller ? Cast<UEnhancedInputComponent>(Controller->InputComponent) : nullptr;
	UEnhancedInputLocalPlayerSubsystem* Subsystem = Controller
		? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Controller->GetLocalPlayer()) : nullptr;
	if (!Input || !Subsystem)
	{
		return;
	}

	RotateAction = NewObject<UInputAction>(this, TEXT("IA_SF_BuildRotate"));
	RotateAction->ValueType = EInputActionValueType::Axis1D;
	ActivateAction = NewObject<UInputAction>(this, TEXT("IA_SF_BuildActivate"));
	BuildMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_SF_Build"));
	BuildMappingContext->MapKey(RotateAction, EKeys::MouseWheelAxis);
	BuildMappingContext->MapKey(ActivateAction, EKeys::E);
	Subsystem->AddMappingContext(BuildMappingContext, 2);
	InputSubsystem = Subsystem;

	Input->BindAction(RotateAction, ETriggerEvent::Triggered, this, &USFBuildComponent::HandleRotateInput);
	Input->BindAction(ActivateAction, ETriggerEvent::Started, this, &USFBuildComponent::ToggleTargetActivation);
}

void USFBuildComponent::HandleRotateInput(const FInputActionValue& Value)
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const APlayerController* Controller = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	const float Wheel = Value.Get<float>();
	if (!Controller || FMath::IsNearlyZero(Wheel))
	{
		return;
	}

	EAxis::Type Axis = EAxis::Z;
	if (Controller->IsInputKeyDown(EKeys::LeftControl))
	{
		Axis = EAxis::Y;
	}
	else if (Controller->IsInputKeyDown(EKeys::LeftAlt))
	{
		Axis = EAxis::X;
	}
	RotateStep(Axis, Wheel > 0.f ? 1 : -1);
}

void USFBuildComponent::CycleBuildMode()
{
	const ESFBuildMode NewMode = BuildMode == ESFBuildMode::Free && IsGridUnlocked() ? ESFBuildMode::Grid : ESFBuildMode::Free;
	if (NewMode == BuildMode)
	{
		return;
	}
	BuildMode = NewMode;
	RotationOffset = SFBuildMath::SnapRotator(RotationOffset, BuildMode == ESFBuildMode::Grid ? GridRotationStep : FreeRotationStep);
	OnBuildModeChanged.Broadcast(BuildMode);
}

bool USFBuildComponent::IsGridUnlocked() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const USFProgressionSubsystem* Progression = GameInstance ? GameInstance->GetSubsystem<USFProgressionSubsystem>() : nullptr;
	return Progression && Progression->GetUpgradeLevel(SFGameplayTags::Upgrade_Build_Grid) > 0;
}

void USFBuildComponent::RotateStep(EAxis::Type Axis, int32 Direction)
{
	if (!HeldBuildable.IsValid())
	{
		return;
	}
	const float Step = BuildMode == ESFBuildMode::Grid ? GridRotationStep : FreeRotationStep;
	const float Delta = Step * FMath::Sign(Direction);
	switch (Axis)
	{
	case EAxis::X: RotationOffset.Roll += Delta; break;
	case EAxis::Y: RotationOffset.Pitch += Delta; break;
	case EAxis::Z: RotationOffset.Yaw += Delta; break;
	default: return;
	}
	RotationOffset = SFBuildMath::SnapRotator(RotationOffset, Step);
}

void USFBuildComponent::ToggleTargetActivation()
{
	FHitResult Hit;
	ASFBuildable* Target = TraceView(ActivationRange, Hit) ? Cast<ASFBuildable>(Hit.GetActor()) : nullptr;
	if (Target && Target->CanToggleActivation())
	{
		Target->ToggleActivation();
	}
}

void USFBuildComponent::NotifyHeld(ASFBuildable* Buildable)
{
	// L'objet n'est masqué qu'au tick suivant : une prise refusée par le joueur ne laisse ainsi aucune trace.
	ClearPreview();
	HeldBuildable = Buildable;
	CurrentPlacement = FPlacement();
}

void USFBuildComponent::NotifyReleased(ASFBuildable* Buildable, const FVector& Velocity, bool bWasHidden)
{
	if (!Buildable || HeldBuildable.Get() != Buildable)
	{
		return;
	}
	const bool bPlace = bWasHidden && Velocity.IsNearlyZero() && bPlacementValid;
	const FPlacement Placement = CurrentPlacement;

	HeldBuildable.Reset();
	ClearPreview();
	SetPlacementValid(false);

	if (bPlace)
	{
		Buildable->PlaceAt(Placement.Location, Placement.Rotation);
	}
	else if (bWasHidden)
	{
		MoveToSafeDrop(*Buildable);
	}
}

void USFBuildComponent::GetView(FVector& OutLocation, FRotator& OutRotation) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (const APlayerController* Controller = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr)
	{
		Controller->GetPlayerViewPoint(OutLocation, OutRotation);
	}
	else if (GetOwner())
	{
		GetOwner()->GetActorEyesViewPoint(OutLocation, OutRotation);
	}
}

bool USFBuildComponent::TraceView(float Distance, FHitResult& OutHit) const
{
	FVector ViewLocation = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;
	GetView(ViewLocation, ViewRotation);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(SFBuildTrace), false, GetOwner());
	if (HeldBuildable.IsValid())
	{
		Params.AddIgnoredActor(HeldBuildable.Get());
	}
	return GetWorld() && GetWorld()->LineTraceSingleByChannel(
		OutHit, ViewLocation, ViewLocation + ViewRotation.Vector() * Distance, ECC_Visibility, Params);
}

USFBuildComponent::FPlacement USFBuildComponent::ComputeFreePlacement(const ASFBuildable& Buildable) const
{
	FVector ViewLocation = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;
	GetView(ViewLocation, ViewRotation);
	const FVector Direction = ViewRotation.Vector();

	FVector BoxCenter, Extent;
	Buildable.GetPlacementBox(BoxCenter, Extent);

	FPlacement Placement;
	Placement.Rotation = FRotator(0.f, ViewRotation.Yaw, 0.f).Quaternion() * RotationOffset.Quaternion();

	const float Support = SFBuildMath::SupportExtent(Extent, Placement.Rotation, Direction);
	const float Distance = GetOwner()->GetSimpleCollisionRadius() + FreeDistance + Support;
	Placement.Location = ViewLocation + Direction * Distance - Placement.Rotation.RotateVector(BoxCenter);

	FHitResult Hit;
	if (TraceView(Distance + Support, Hit))
	{
		Placement.Location = SFBuildMath::PivotAgainstSurface(Hit.ImpactPoint, Hit.ImpactNormal, Placement.Rotation, BoxCenter, Extent);
	}
	Placement.bValid = IsSpaceFree(Buildable, Placement, bFreeModeBlocksOverlap);
	return Placement;
}

bool USFBuildComponent::ComputeGridPlacement(const ASFBuildable& Buildable, FPlacement& OutPlacement) const
{
	FHitResult Hit;
	if (!TraceView(GridPlacementRange, Hit))
	{
		return false;
	}

	FVector ViewLocation = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;
	GetView(ViewLocation, ViewRotation);

	FVector BoxCenter, Extent;
	Buildable.GetPlacementBox(BoxCenter, Extent);

	// Repère de la grille : le lacet de l'objet visé (accroche), sinon le monde. Son inclinaison n'est pas reprise,
	// pour que la rotation choisie à la molette donne la même orientation partout (ex. prolonger un mur).
	const ASFBuildable* Target = Cast<ASFBuildable>(Hit.GetActor());
	FQuat Frame = FQuat::Identity;
	FVector Origin = FVector::ZeroVector;
	FVector TargetExtent = FVector::ZeroVector;
	if (Target)
	{
		FVector TargetCenter, LocalExtent;
		Target->GetPlacementBox(TargetCenter, LocalExtent);
		const FQuat TargetQuat = Target->GetActorQuat();

		// Cap de la cible : son axe avant, ou son axe droit si elle est dressée à la verticale.
		const FVector Forward = TargetQuat.GetAxisX();
		const FVector Right = TargetQuat.GetAxisY();
		const float TargetYaw = Forward.Size2D() > 0.5f
			? FMath::RadiansToDegrees(FMath::Atan2(Forward.Y, Forward.X))
			: FMath::RadiansToDegrees(FMath::Atan2(Right.Y, Right.X)) - 90.f;

		Frame = FRotator(0.f, TargetYaw, 0.f).Quaternion();
		Origin = Target->GetActorLocation() + TargetQuat.RotateVector(TargetCenter);

		// Encombrement de la cible dans ce repère.
		const FQuat TargetInFrame = Frame.Inverse() * TargetQuat;
		TargetExtent = FVector(
			SFBuildMath::SupportExtent(LocalExtent, TargetInFrame, FVector::ForwardVector),
			SFBuildMath::SupportExtent(LocalExtent, TargetInFrame, FVector::RightVector),
			SFBuildMath::SupportExtent(LocalExtent, TargetInFrame, FVector::UpVector));
	}

	const float Yaw = SFBuildMath::SnapAngle(ViewRotation.Yaw - Frame.Rotator().Yaw, GridViewAlignmentStep);
	const FQuat LocalRotation = FRotator(0.f, Yaw, 0.f).Quaternion() * RotationOffset.Quaternion();

	const FVector LocalHit = Frame.UnrotateVector(Hit.ImpactPoint - Origin);
	const FVector LocalNormal = Frame.UnrotateVector(Hit.ImpactNormal);
	const FVector AbsNormal = LocalNormal.GetAbs();
	const int32 NormalAxis = AbsNormal.X >= AbsNormal.Y && AbsNormal.X >= AbsNormal.Z ? 0 : (AbsNormal.Y >= AbsNormal.Z ? 1 : 2);

	FVector LocalCenter = FVector::ZeroVector;
	for (int32 Axis = 0; Axis < 3; ++Axis)
	{
		FVector AxisVector = FVector::ZeroVector;
		AxisVector[Axis] = 1.f;
		const float Half = SFBuildMath::SupportExtent(Extent, LocalRotation, AxisVector);

		if (Axis == NormalAxis)
		{
			// Posé à fleur de la face visée.
			const float Sign = LocalNormal[Axis] >= 0.f ? 1.f : -1.f;
			LocalCenter[Axis] = (Target ? Sign * TargetExtent[Axis] : LocalHit[Axis]) + Sign * Half;
		}
		else if (!Target)
		{
			LocalCenter[Axis] = SFBuildMath::SnapToCells(LocalHit[Axis], Half, GridCellSize);
		}
		else if (2.f * TargetExtent[Axis] >= GridCellSize - 1.f)
		{
			// Cases comptées depuis le bord de l'objet visé.
			LocalCenter[Axis] = SFBuildMath::SnapToCells(LocalHit[Axis] + TargetExtent[Axis], Half, GridCellSize) - TargetExtent[Axis];
		}
		// Sinon (objet visé plus fin qu'une case, ex. tranche d'une plaque) : centres alignés.
	}

	OutPlacement.Rotation = Frame * LocalRotation;
	const FVector Center = Origin + Frame.RotateVector(LocalCenter);
	OutPlacement.Location = Center - OutPlacement.Rotation.RotateVector(BoxCenter);
	OutPlacement.bValid = IsSpaceFree(Buildable, OutPlacement, true);
	return true;
}

bool USFBuildComponent::IsSpaceFree(const ASFBuildable& Buildable, const FPlacement& Placement, bool bCheckBody) const
{
	FVector BoxCenter, Extent;
	Buildable.GetPlacementBox(BoxCenter, Extent);
	const FVector Center = Placement.Location + Placement.Rotation.RotateVector(BoxCenter);
	const FCollisionShape Shape = FCollisionShape::MakeBox((Extent - FVector(OverlapTolerance)).ComponentMax(FVector(0.5f)));

	FCollisionQueryParams Params(SCENE_QUERY_STAT(SFBuildOverlap), false, &Buildable);
	if (GetWorld()->OverlapAnyTestByObjectType(Center, Placement.Rotation, FCollisionObjectQueryParams(ECC_Pawn), Shape, Params))
	{
		return false;
	}
	if (!bCheckBody)
	{
		return true;
	}

	Params.AddIgnoredActor(GetOwner());
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByProfile(Overlaps, Center, Placement.Rotation, SFCollision::Profile_BuildPreview, Shape, Params);
	for (const FOverlapResult& Overlap : Overlaps)
	{
		// Seuls les corps solides gênent : les zones de détection (ascenseur, boutique) laissent passer les objets.
		const UPrimitiveComponent* Other = Overlap.GetComponent();
		if (Other && Other->GetCollisionResponseToChannel(SFCollision::Channel_Grabbable) == ECR_Block)
		{
			return false;
		}
	}
	return true;
}

void USFBuildComponent::UpdatePreview()
{
	ASFBuildable* Buildable = HeldBuildable.Get();
	if (!Buildable || !Buildable->IsHeld())
	{
		if (!PreviewMeshes.IsEmpty())
		{
			ClearPreview();
		}
		SetPlacementValid(false);
		return;
	}

	if (PreviewMeshes.IsEmpty())
	{
		CreatePreview(*Buildable);
		// Sans mesh à montrer, l'objet reste visible en main.
		if (PreviewMeshes.IsEmpty())
		{
			return;
		}
		Buildable->SetPreviewHidden(true);
	}

	FPlacement Placement;
	bool bHasPlacement = true;
	if (BuildMode == ESFBuildMode::Grid)
	{
		bHasPlacement = ComputeGridPlacement(*Buildable, Placement);
	}
	else
	{
		Placement = ComputeFreePlacement(*Buildable);
	}
	CurrentPlacement = Placement;

	const FTransform ActorTransform(Placement.Rotation, Placement.Location);
	UMaterialInterface* Material = Placement.bValid ? ValidPreviewMaterial : InvalidPreviewMaterial;
	for (int32 Index = 0; Index < PreviewMeshes.Num(); ++Index)
	{
		UStaticMeshComponent* Preview = PreviewMeshes[Index];
		Preview->SetVisibility(bHasPlacement);
		Preview->SetWorldTransform(PreviewOffsets[Index] * ActorTransform);
		for (int32 Slot = 0; Slot < Preview->GetNumMaterials(); ++Slot)
		{
			// Matériau nul : retour à celui du mesh.
			Preview->SetMaterial(Slot, Material);
		}
	}
	SetPlacementValid(Placement.bValid);
}

void USFBuildComponent::CreatePreview(const ASFBuildable& Buildable)
{
	// Décalages sans l'échelle de l'acteur : chaque mesh d'aperçu reçoit son échelle monde.
	const FTransform ActorTransform(Buildable.GetActorQuat(), Buildable.GetActorLocation());

	TInlineComponentArray<UStaticMeshComponent*> Sources(&Buildable);
	for (const UStaticMeshComponent* Source : Sources)
	{
		if (!Source->GetStaticMesh())
		{
			continue;
		}
		UStaticMeshComponent* Preview = NewObject<UStaticMeshComponent>(GetOwner());
		Preview->SetUsingAbsoluteLocation(true);
		Preview->SetUsingAbsoluteRotation(true);
		Preview->SetUsingAbsoluteScale(true);
		Preview->SetStaticMesh(Source->GetStaticMesh());
		Preview->SetCollisionProfileName(SFCollision::Profile_BuildPreview);
		Preview->SetGenerateOverlapEvents(false);
		Preview->SetCanEverAffectNavigation(false);
		Preview->SetCastShadow(false);
		Preview->RegisterComponent();
		PreviewMeshes.Add(Preview);
		PreviewOffsets.Add(Source->GetComponentTransform().GetRelativeTransform(ActorTransform));
	}
}

void USFBuildComponent::ClearPreview()
{
	for (UStaticMeshComponent* Preview : PreviewMeshes)
	{
		if (IsValid(Preview))
		{
			Preview->DestroyComponent();
		}
	}
	PreviewMeshes.Reset();
	PreviewOffsets.Reset();
}

void USFBuildComponent::SetPlacementValid(bool bValid)
{
	if (bPlacementValid != bValid)
	{
		bPlacementValid = bValid;
		OnPlacementValidityChanged.Broadcast(bValid);
	}
}

void USFBuildComponent::MoveToSafeDrop(ASFBuildable& Buildable) const
{
	FVector ViewLocation = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;
	GetView(ViewLocation, ViewRotation);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(SFBuildDrop), false, GetOwner());
	Params.AddIgnoredActor(&Buildable);

	FVector BoxCenter, Extent;
	Buildable.GetPlacementBox(BoxCenter, Extent);
	const FQuat Rotation = Buildable.GetActorQuat();

	// On vise le centre de l'encombrement : le pivot peut être ailleurs (à la base du mesh, par exemple).
	const FVector Center = Buildable.GetActorLocation() + Rotation.RotateVector(BoxCenter);
	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, Center, ECC_Visibility, Params))
	{
		// La vitesse d'un lancer est conservée.
		Buildable.SetActorLocation(SFBuildMath::PivotAgainstSurface(Hit.ImpactPoint, Hit.ImpactNormal, Rotation, BoxCenter, Extent),
			false, nullptr, ETeleportType::TeleportPhysics);
	}
}
