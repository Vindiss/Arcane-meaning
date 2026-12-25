#include "SFCharacter.h"
#include "SFBuildBase.h"
#include "SFComponentUtils.h"
#include "SFItemBase.h"
#include "SFMagicShop.h"
#include "SFPortal.h"
#include "SFPortalBookWidget.h"
#include "SFSettingsSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "Sound/SoundBase.h"
#include "Materials/MaterialInterface.h"

namespace
{
	/** Renvoie l'étiquette de gameplay portant ce nom. */
	FGameplayTag SFTag(const TCHAR* Name)
	{
		return FGameplayTag::RequestGameplayTag(FName(Name), false);
	}

	/** Canal de trace utilisé par le jeu (Visibility). */
	ETraceTypeQuery SFVisibility()
	{
		return UEngineTypes::ConvertToTraceType(ECC_Visibility);
	}
}

/** Active le Tick. */
ASFCharacter::ASFCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
}

/** Event : affiche l'interface et règle le saut. */
void ASFCharacter::BeginPlay()
{
	CameraComp = SFFindComponent<UCameraComponent>(this, TEXT("FirstPersonCamera"));
	HandleComp = SFFindComponent<UPhysicsHandleComponent>(this, TEXT("PhysicsHandle"));
	ItemAnchor = SFFindComponent<USceneComponent>(this, TEXT("Item"));
	GhostMesh = SFFindComponent<UStaticMeshComponent>(this, TEXT("PrecisionGhost"));
	GridComp = SFFindComponent<USceneComponent>(this, TEXT("PrecisionGrid"));

	Super::BeginPlay();

	GetCapsuleComponent()->OnComponentBeginOverlap.AddUniqueDynamic(this, &ASFCharacter::OnCapsuleBeginOverlap);
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (UUserWidget* HUD = CreateWidget<UUserWidget>(PlayerController, HUDWidgetClass))
	{
		HUD->AddToViewport(0);
	}
	GetCharacterMovement()->JumpZVelocity = JumpForce;

	// Réglages du joueur : champ de vision et volumes, puis mises à jour en direct depuis l'écran Options.
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this))
	{
		Settings->OnSettingsChanged.AddUObject(this, &ASFCharacter::OnSettingsChanged);
		Settings->ApplyAudio();
	}
	OnSettingsChanged();
}

/** Event : arrête d'écouter les réglages. */
void ASFCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this))
	{
		Settings->OnSettingsChanged.RemoveAll(this);
	}
	Super::EndPlay(EndPlayReason);
}

/** Event : un réglage a changé, la caméra reprend le champ de vision choisi. */
void ASFCharacter::OnSettingsChanged()
{
	const USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this);
	if (CameraComp && Settings)
	{
		CameraComp->SetFieldOfView(Settings->GetFieldOfView());
	}
}

/** Vrai si le tremblement de caméra est permis (désactivé par « réduction des effets »). */
bool ASFCharacter::IsCameraShakeAllowed() const
{
	const USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this);
	return !Settings || !Settings->GetReduceEffects();
}

/** Touche choisie par le joueur pour une commande. */
FKey ASFCharacter::GetCommandKey(FName Command) const
{
	const USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this);
	return Settings ? Settings->GetKey(Command) : EKeys::Invalid;
}

/** (Re)branche les touches pause et interaction, hors Enhanced Input. */
void ASFCharacter::BindCommandKeys()
{
	if (!InputComponent)
	{
		return;
	}
	InputComponent->KeyBindings.Reset();
	InputComponent->BindKey(GetCommandKey(SFKey::Pause), IE_Pressed, this, &ASFCharacter::OnPauseKey);
	InputComponent->BindKey(GetCommandKey(SFKey::Interact), IE_Pressed, this, &ASFCharacter::OnShopKey);
}

/** Branche les commandes du joueur. */
void ASFCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxisKey(EKeys::MouseWheelAxis, this, &ASFCharacter::OnMouseWheel);
	BindCommandKeys();
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this))
	{
		Settings->OnKeysChanged.RemoveAll(this);
		Settings->OnKeysChanged.AddUObject(this, &ASFCharacter::BindCommandKeys);
	}

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input)
	{
		return;
	}
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASFCharacter::OnLook);
	Input->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ASFCharacter::OnLook);
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASFCharacter::OnMove);
	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Input->BindAction(RightClickAction, ETriggerEvent::Started, this, &ASFCharacter::OnRightClickStarted);
	Input->BindAction(RightClickAction, ETriggerEvent::Triggered, this, &ASFCharacter::OnRightClickTriggered);
	Input->BindAction(RightClickAction, ETriggerEvent::Completed, this, &ASFCharacter::OnRightClickCompleted);
	Input->BindAction(LeftClickAction, ETriggerEvent::Started, this, &ASFCharacter::OnLeftClickStarted);
	Input->BindAction(LeftClickAction, ETriggerEvent::Triggered, this, &ASFCharacter::OnLeftClickTriggered);
	Input->BindAction(EquipAction, ETriggerEvent::Started, this, &ASFCharacter::OnEquipStarted);
	Input->BindAction(SprintAction, ETriggerEvent::Triggered, this, &ASFCharacter::OnSprint);
	Input->BindAction(ActivateBuildAction, ETriggerEvent::Triggered, this, &ASFCharacter::TurnOnOff);
	Input->BindAction(PrecisionBuildAction, ETriggerEvent::Started, this, &ASFCharacter::OnPrecisionBuild);
	Input->BindAction(ReleaseAction, ETriggerEvent::Started, this, &ASFCharacter::OnReleaseSelection);
	Input->BindAction(RotateModeAction, ETriggerEvent::Started, this, &ASFCharacter::OnRotateMode);
}

/** Event : regard, charge de lancer, pas et construction précise. */
void ASFCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateLookAndCarry();
	ThrowChargeUpdate(DeltaSeconds);
	FootstepUpdate(DeltaSeconds);
	if (bPrecisionMode)
	{
		UpdatePrecisionBuild();
	}
}

/** Event : action « regarder ». */
void ASFCharacter::OnLook(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	Aim(Axis.X, Axis.Y);
}

/** Event : action « se déplacer ». */
void ASFCharacter::OnMove(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	Move(Axis.X, Axis.Y);
}

/** Déplace le joueur (droite / avant). */
void ASFCharacter::Move(float Right, float Forward)
{
	AddMovementInput(GetActorRightVector(), Right);
	AddMovementInput(GetActorForwardVector(), Forward);
}

/** Oriente la caméra, ou tourne l'objet tenu si le clic droit est maintenu. */
void ASFCharacter::Aim(float Yaw, float Pitch)
{
	const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (PlayerController && PlayerController->IsInputKeyDown(GetCommandKey(SFKey::Grab)) && IsGrabbing())
	{
		RotateHeld(Yaw, Pitch, 0.f);
		return;
	}
	// La sensibilité de la souris (options) ne change que la caméra, pas la rotation de l'objet tenu.
	const USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this);
	const float Sensitivity = Settings ? Settings->GetMouseSensitivity() : 1.f;
	AddControllerYawInput(Yaw * Sensitivity);
	AddControllerPitchInput(Pitch * Sensitivity);
}

/** Event : clic droit, début d'appui. */
void ASFCharacter::OnRightClickStarted()
{
	if (bPrecisionMode)
	{
		SelectPrecisionBuilding();
	}
	else if (IsGrabbing())
	{
		bRotating = true;
	}
}

/** Event : clic droit maintenu. */
void ASFCharacter::OnRightClickTriggered()
{
	if (bPrecisionMode)
	{
		return;
	}
	if (IsEquipped())
	{
		UseSecondary();
	}
	else if (IsGrabbing())
	{
		bRotating = true;
	}
	else
	{
		GrabObject();
	}
}

/** Event : clic droit relâché. */
void ASFCharacter::OnRightClickCompleted()
{
	bRotating = false;
}

/** Event : clic gauche, début d'appui. */
void ASFCharacter::OnLeftClickStarted()
{
	if (bPrecisionMode)
	{
		PlacePrecisionBuilding();
	}
}

/** Event : clic gauche maintenu. */
void ASFCharacter::OnLeftClickTriggered()
{
	if (bPrecisionMode)
	{
		return;
	}
	if (IsEquipped())
	{
		UsePrimary();
	}
	else
	{
		FreezeBuild();
	}
}

/** Event : touche d'équipement. */
void ASFCharacter::OnEquipStarted()
{
	// E ne fait qu'équiper : poser et lancer se font avec A (ThrowChargeUpdate).
	const ASFItemBase* Held = Cast<ASFItemBase>(GrabbedActor);
	if (!IsEquipped() && (!IsGrabbing() || (Held && Held->bEquippable)))
	{
		EquipItem();
	}
}

/** Event : bascule entre course et marche. */
void ASFCharacter::OnSprint()
{
	bSprintToggle = !bSprintToggle;
	GetCharacterMovement()->MaxWalkSpeed = bSprintToggle ? SprintSpeed : WalkSpeed;
}

/** Event : touche de construction précise. */
void ASFCharacter::OnPrecisionBuild()
{
	TogglePrecisionBuild();
}

/** Event : annule la sélection en construction précise. */
void ASFCharacter::OnReleaseSelection()
{
	if (bPrecisionMode)
	{
		ClearPrecisionBuilding();
	}
}

/** Event : tourne la construction sélectionnée. */
void ASFCharacter::OnRotateMode()
{
	if (bPrecisionMode)
	{
		RotatePrecisionBuilding();
	}
}

/** Event : molette de la souris (distance ou sensibilité). */
void ASFCharacter::OnMouseWheel(float AxisValue)
{
	if (!IsGrabbing())
	{
		return;
	}
	const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (PlayerController && PlayerController->IsInputKeyDown(GetCommandKey(SFKey::Distance)))
	{
		HoldDistance = FMath::Clamp(HoldDistance + AxisValue * 40.f, 120.f, 900.f);
	}
	else
	{
		RotateSensMul = FMath::Clamp(RotateSensMul + AxisValue * 0.1f, 0.2f, 3.f);
	}
}

/** Event : touche P, ouvre ou ferme le menu pause. */
void ASFCharacter::OnPauseKey()
{
	if (bMenuOpen)
	{
		bMenuOpen = false;
		if (PauseMenuWidget)
		{
			PauseMenuWidget->RemoveFromParent();
		}
		return;
	}
	PauseMenuWidget = CreateWidget<UUserWidget>(UGameplayStatics::GetPlayerController(this, 0), PauseMenuWidgetClass);
	if (PauseMenuWidget)
	{
		PauseMenuWidget->AddToViewport(0);
		bMenuOpen = true;
	}
}

/** Event : touche E, ouvre la boutique près du parchemin, ou, les mains libres sur un portail, actionne son cadran (sinon ouvre le carnet). */
void ASFCharacter::OnShopKey()
{
	if (bTouchScroll)
	{
		OpenShop();
		bTouchScroll = false;
		return;
	}
	ASFPortal* Portal = Cast<ASFPortal>(CurrentLook);
	if (Portal && !IsGrabbing() && !IsEquipped() && !bMenuOpen)
	{
		if (!Portal->UseDialPart(LookHit.GetComponent()))
		{
			USFPortalBookWidget::Open(UGameplayStatics::GetPlayerController(this, 0), Portal);
		}
	}
}

/** Ouvre la boutique. */
void ASFCharacter::OpenShop()
{
	if (UUserWidget* Shop = CreateWidget<UUserWidget>(UGameplayStatics::GetPlayerController(this, 0), ShopWidgetClass))
	{
		Shop->AddToViewport(0);
	}
}

/** Event : le joueur touche le parchemin-boutique. */
void ASFCharacter::OnCapsuleBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (Cast<ASFMagicShop>(OtherActor))
	{
		bTouchScroll = true;
	}
}

/** Met à jour l'objet regardé et son contour. */
void ASFCharacter::TraceFunction()
{
	if (!CameraComp)
	{
		return;
	}
	const FVector Start = CameraComp->GetComponentLocation();
	const TArray<AActor*> Ignore;
	UKismetSystemLibrary::LineTraceSingle(this, Start, Start + CameraComp->GetForwardVector() * 300.f, SFVisibility(),
		false, Ignore, EDrawDebugTrace::ForOneFrame, LookHit, true);

	ASFItemBase* Item = Cast<ASFItemBase>(LookHit.GetActor());
	if (Item && Item == CurrentLook)
	{
		return;
	}
	if (IsValid(CurrentLook))
	{
		CurrentLook->OutlineEnd();
		CurrentLook = nullptr;
	}
	if (Item)
	{
		Item->OutlineStart();
		CurrentLook = Item;
	}
}

/** Suit l'objet tenu après le lancer de rayon. */
void ASFCharacter::UpdateLookAndCarry()
{
	TraceFunction();
	if (!IsValid(GrabbedActor))
	{
		GameplayTags.RemoveTag(SFTag(TEXT("Player.GrabbedObject")));
		return;
	}
	if (!IsGrabbing() || !HandleComp)
	{
		return;
	}
	if (IsValid(HandleComp->GetGrabbedComponent()))
	{
		UpdateHeldTransform();
	}
	else
	{
		HandState = ESFHandState::Idle;
		bRotating = false;
	}
}

/** Vrai si l'acteur visé n'est pas celui sur lequel le joueur est debout. */
bool ASFCharacter::CheckBelow(const AActor* Target) const
{
	const TArray<AActor*> Ignore;
	FHitResult Hit;
	UKismetSystemLibrary::LineTraceSingle(this, GetActorLocation(), GetActorLocation() - FVector(0.f, 0.f, 200.f),
		SFVisibility(), false, Ignore, EDrawDebugTrace::None, Hit, true);
	return Hit.GetActor() != Target;
}

/** Attrape l'objet visé. */
void ASFCharacter::GrabObject()
{
	AActor* Target = LookHit.GetActor();
	UPrimitiveComponent* Component = LookHit.GetComponent();
	if (!IsValid(Target) || !Cast<ISFInteractable>(Target) || !Component || !HandleComp || !CameraComp
		|| !CheckBelow(Target))
	{
		return;
	}
	if (!Cast<ASFItemBase>(Target)->bGrabable)
	{
		return;
	}
	Component->SetUseCCD(true);
	HandleComp->GrabComponentAtLocationWithRotation(Component, NAME_None, Component->GetComponentLocation(),
		Component->GetComponentRotation());
	GrabbedActor = Target;
	GrabbedComponent = Component;
	Component->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GameplayTags.AddTag(SFTag(TEXT("Player.GrabbedObject")));
	HeldRelRotation = UKismetMathLibrary::InverseTransformRotation(CameraComp->GetComponentTransform(),
		Component->GetComponentRotation());
	HandState = ESFHandState::Grabbing;
	bRotating = false;

	// Distance de port : demi-diagonale du mesh saisi x son échelle.
	if (const UStaticMeshComponent* HeldMesh = Cast<UStaticMeshComponent>(Component))
	{
		FVector Min;
		FVector Max;
		HeldMesh->GetLocalBounds(Min, Max);
		const float L = (Max - Min).Size();
		const float SV = HeldMesh->GetComponentScale().Size();
		HoldDistance = FMath::Clamp(((L * 0.5f) * (SV / 1.732f)) * 1.6f + 80.f, 200.f, 400.f);
	}
	UGameplayStatics::PlaySound2D(this, PickupSound, 0.5f, FMath::FRandRange(0.9f, 1.15f), 0.f, nullptr, nullptr, true);
}

/** Relâche l'objet tenu, en le lançant si demandé. */
void ASFCharacter::ReleaseObject(bool bThrow)
{
	if (!IsGrabbing() || !HandleComp)
	{
		return;
	}
	UPrimitiveComponent* Held = HandleComp->GetGrabbedComponent();
	if (!IsValid(Held))
	{
		return;
	}
	Held->SetUseCCD(false);
	HandleComp->ReleaseComponent();
	if (GrabbedComponent)
	{
		GrabbedComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	}
	GameplayTags.RemoveTag(SFTag(TEXT("Player.GrabbedObject")));
	if (bThrow)
	{
		if (ISFInteractable* Interactable = Cast<ISFInteractable>(GrabbedActor))
		{
			Interactable->ThrowObject(ThrowForce);
		}
	}
	GrabbedActor = nullptr;
	HandState = ESFHandState::Idle;
	bRotating = false;
}

/** Équipe l'objet visé ou tenu. */
void ASFCharacter::EquipItem()
{
	EquipActor = LookHit.GetActor();
	EquipComp = LookHit.GetComponent();
	if (IsGrabbing())
	{
		EquipActor = GrabbedActor;
		EquipComp = GrabbedComponent;
	}
	const ASFItemBase* Item = Cast<ASFItemBase>(EquipActor);
	if (!IsValid(EquipActor) || !Cast<ISFInteractable>(EquipActor))
	{
		return;
	}
	if (!Item || !Item->bEquippable)
	{
		if (IsGrabbing())
		{
			ReleaseObject(false);
		}
		return;
	}
	if (!EquipComp || !HandleComp || !ItemAnchor)
	{
		return;
	}
	EquipComp->SetUseCCD(false);
	HandleComp->ReleaseComponent();
	EquipComp->AttachToComponent(ItemAnchor, FAttachmentTransformRules(EAttachmentRule::SnapToTarget,
		EAttachmentRule::SnapToTarget, EAttachmentRule::KeepWorld, true));
	EquipComp->SetRelativeLocation(Item->LocationOffset);
	EquipComp->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	EquipComp->SetRelativeRotation(Item->RotationOffset);
	EquipComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GameplayTags.AddTag(SFTag(TEXT("Player.Equipped")));
	GameplayTags.RemoveTag(SFTag(TEXT("Player.GrabbedObject")));
	GrabbedActor = EquipActor;
	GrabbedComponent = EquipComp;
	HandState = ESFHandState::Equipped;
	bRotating = false;
	UGameplayStatics::PlaySound2D(this, EquipSound, 0.5f, FMath::FRandRange(0.95f, 1.1f), 0.f, nullptr, nullptr, true);
}

/** Repose l'outil équipé, en le lançant si demandé. */
void ASFCharacter::UnEquip(bool bThrow)
{
	if (!IsEquipped())
	{
		return;
	}
	if (GrabbedComponent)
	{
		GrabbedComponent->DetachFromComponent(FDetachmentTransformRules(EDetachmentRule::KeepWorld, false));
		GrabbedComponent->SetSimulatePhysics(true);
		GrabbedComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		GrabbedComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		GrabbedComponent->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::None);
	}
	GameplayTags.RemoveTag(SFTag(TEXT("Player.Equipped")));
	GameplayTags.RemoveTag(SFTag(TEXT("Player.GrabbedObject")));
	if (bThrow)
	{
		if (ISFInteractable* Interactable = Cast<ISFInteractable>(GrabbedActor))
		{
			Interactable->ThrowObject(ThrowForce);
		}
	}
	GrabbedActor = nullptr;
	HandState = ESFHandState::Idle;
	bRotating = false;
}

/** Action principale de l'outil. */
void ASFCharacter::UsePrimary()
{
	if (ISFInteractable* Interactable = Cast<ISFInteractable>(GrabbedActor))
	{
		Interactable->UseToolPrimary();
	}
}

/** Action secondaire de l'outil. */
void ASFCharacter::UseSecondary()
{
	if (ISFInteractable* Interactable = Cast<ISFInteractable>(GrabbedActor))
	{
		Interactable->UseToolSecondary();
	}
}

/** Fige ou défige la construction tenue ou visée. */
void ASFCharacter::FreezeBuild()
{
	AActor* Target = LookHit.GetActor();
	ISFInteractable* Looked = Cast<ISFInteractable>(Target);
	if (!IsValid(Target) || !Looked)
	{
		return;
	}
	if (!IsGrabbing())
	{
		Looked->ToggleFreeze();
		return;
	}
	UPrimitiveComponent* Held = HandleComp ? HandleComp->GetGrabbedComponent() : nullptr;
	if (!IsValid(Held))
	{
		return;
	}
	Held->SetUseCCD(false);
	HandleComp->ReleaseComponent();
	if (GrabbedComponent)
	{
		GrabbedComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	}
	GameplayTags.RemoveTag(SFTag(TEXT("Player.GrabbedObject")));
	if (ISFInteractable* Interactable = Cast<ISFInteractable>(GrabbedActor))
	{
		Interactable->ToggleFreeze();
	}
	HandState = ESFHandState::Idle;
	bRotating = false;
}

/** Allume ou éteint l'objet regardé. */
void ASFCharacter::TurnOnOff()
{
	if (IsValid(CurrentLook))
	{
		CurrentLook->ToggleOnOff();
	}
}

/** Place la cible du HandleComp devant la caméra. */
void ASFCharacter::UpdateHeldTransform()
{
	if (!CameraComp || !HandleComp)
	{
		return;
	}
	HandleComp->SetTargetLocation(CameraComp->GetComponentLocation() + CameraComp->GetForwardVector() * HoldDistance);
	HandleComp->SetTargetRotation(UKismetMathLibrary::TransformRotation(CameraComp->GetComponentTransform(),
		HeldRelRotation));
}

/** Tourne l'objet tenu en repère caméra. */
void ASFCharacter::RotateHeld(float DYaw, float DPitch, float DRoll)
{
	const FQuat Yaw(FVector::UpVector, FMath::DegreesToRadians(DYaw * RotateYawSpeed * RotateSensMul));
	const FQuat Pitch(FVector::RightVector, FMath::DegreesToRadians(DPitch * RotatePitchSpeed * RotateSensMul));
	const FQuat Roll(FVector::ForwardVector, FMath::DegreesToRadians(DRoll));
	HeldRelRotation = (Roll * Pitch * Yaw * HeldRelRotation.Quaternion()).Rotator();
}

/** Gère la touche A : appui court pour poser, maintien pour charger un lancer. */
void ASFCharacter::ThrowChargeUpdate(float DeltaSeconds)
{
	const APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!PlayerController)
	{
		return;
	}
	const bool bDown = PlayerController->IsInputKeyDown(GetCommandKey(SFKey::Drop));

	// Appui : on ne charge que si un objet était déjà en main à la frame précédente.
	if (bDown && !bEPrev)
	{
		// En construction précise, A annule la sélection (IA_Release) : rien à poser.
		bChargingThrow = bNonIdlePrev && !bPrecisionMode;
		EHoldTime = 0.f;
	}

	// Maintien : la force suit le temps de charge.
	if (bDown && bChargingThrow)
	{
		EHoldTime += DeltaSeconds;
		if (EHoldTime > ThrowTapTime)
		{
			ThrowForce = FMath::GetMappedRangeValueClamped(FVector2D(0.f, MaxHoldReleasedTime),
				FVector2D(MinThrowForce, MaxThrowForce), EHoldTime - ThrowTapTime);
			const FVector2D ForceRange(MinThrowForce, MaxThrowForce);
			if (CameraManager && ThrowChargeShake && IsCameraShakeAllowed())
			{
				CameraManager->StartCameraShake(ThrowChargeShake,
					FMath::GetMappedRangeValueClamped(ForceRange, FVector2D(0.6f, 3.f), ThrowForce));
			}
			ChargeSfxTimer += DeltaSeconds;
			if (ChargeSfxTimer > FMath::GetMappedRangeValueClamped(ForceRange, FVector2D(0.4f, 0.1f), ThrowForce))
			{
				UGameplayStatics::PlaySound2D(this, ChargeTickSound, 0.45f,
					FMath::GetMappedRangeValueClamped(ForceRange, FVector2D(0.8f, 2.f), ThrowForce), 0.f, nullptr,
					nullptr, true);
				ChargeSfxTimer = 0.f;
			}
		}
	}

	// Relâchement : lancer après une charge, sinon simple appui.
	if (!bDown && bChargingThrow)
	{
		bChargingThrow = false;
		if (EHoldTime > ThrowTapTime)
		{
			if (CameraManager && ThrowChargeShake)
			{
				CameraManager->StopAllInstancesOfCameraShake(ThrowChargeShake, true);
			}
			if (IsGrabbing())
			{
				ReleaseObject(true);
			}
			else if (IsEquipped())
			{
				UnEquip(true);
			}
			UGameplayStatics::PlaySound2D(this, ThrowSound, FMath::GetMappedRangeValueClamped(
				FVector2D(MinThrowForce, MaxThrowForce), FVector2D(0.5f, 1.f), ThrowForce), 1.f, 0.f, nullptr,
				nullptr, true);
			ThrowForce = 0.f;
		}
		else if (IsEquipped())
		{
			UnEquip(false);
		}
		else if (IsGrabbing())
		{
			ReleaseObject(false);
		}
	}

	bEPrev = bDown;
	bNonIdlePrev = IsGrabbing() || IsEquipped();
}

/** Joue les bruits de pas. */
void ASFCharacter::FootstepUpdate(float DeltaSeconds)
{
	const float Speed = GetVelocity().Size2D();
	if (!GetCharacterMovement()->IsMovingOnGround() || Speed <= 50.f)
	{
		return;
	}
	StepDistance += Speed * DeltaSeconds;
	if (StepDistance > StepStride)
	{
		UGameplayStatics::PlaySound2D(this, StepSound, FMath::FRandRange(0.25f, 0.35f),
			FMath::FRandRange(0.85f, 1.15f), 0.f, nullptr, nullptr, true);
		StepDistance = 0.f;
	}
}

/** Entre ou sort du mode construction précise. */
void ASFCharacter::TogglePrecisionBuild()
{
	if (bPrecisionMode)
	{
		bPrecisionMode = false;
		ClearPrecisionBuilding();
		if (GridComp)
		{
			GridComp->SetVisibility(false);
		}
	}
	else if (!HandleComp || !IsValid(HandleComp->GetGrabbedComponent()))
	{
		bPrecisionMode = true;
	}
}

/** Sélectionne la construction visée. */
void ASFCharacter::SelectPrecisionBuilding()
{
	if (IsValid(PrecisionBuilding))
	{
		return;
	}
	ASFBuildBase* Build = Cast<ASFBuildBase>(LookHit.GetActor());
	UStaticMeshComponent* Root = Build ? Cast<UStaticMeshComponent>(Build->GetRootComponent()) : nullptr;
	if (!Root || !GhostMesh)
	{
		return;
	}
	PrecisionBuilding = Build;
	bPrecisionWasSimulating = Root->IsSimulatingPhysics();
	bPrecisionWasTicking = Build->IsActorTickEnabled();
	Build->SetActorTickEnabled(false);
	Root->SetSimulatePhysics(false);
	Build->SetActorEnableCollision(false);
	Build->SetActorHiddenInGame(true);
	PrecisionYaw = Build->GetActorRotation().Yaw;
	GhostMesh->SetStaticMesh(Root->GetStaticMesh());
	GhostMesh->SetWorldScale3D(Build->GetActorScale3D());
	bPrecisionValid = false;
}

/** Met à jour la grille et l'aperçu. */
void ASFCharacter::UpdatePrecisionBuild()
{
	FVector FloorPoint;
	if (!FindPrecisionFloor(FloorPoint))
	{
		if (GridComp)
		{
			GridComp->SetVisibility(false);
		}
		if (GhostMesh)
		{
			GhostMesh->SetVisibility(false);
		}
		bPrecisionValid = false;
		return;
	}
	if (GridComp)
	{
		GridComp->SetWorldLocationAndRotation(FloorPoint + FVector(0.f, 0.f, 2.f), FRotator::ZeroRotator, false,
			nullptr, ETeleportType::TeleportPhysics);
		GridComp->SetVisibility(true);
	}
	if (IsValid(PrecisionBuilding))
	{
		ShowPrecisionGhost(FloorPoint);
	}
}

/** Cherche un sol plat sous le point visé. */
bool ASFCharacter::FindPrecisionFloor(FVector& OutFloorPoint) const
{
	if (!CameraComp)
	{
		return false;
	}
	const TArray<AActor*> Ignore;
	const FVector Start = CameraComp->GetComponentLocation();
	FHitResult Look;
	const bool bLook = UKismetSystemLibrary::LineTraceSingle(this, Start, Start + CameraComp->GetForwardVector() * 1100.f,
		SFVisibility(), false, Ignore, EDrawDebugTrace::None, Look, true);

	const FVector Snapped = Look.ImpactPoint.GridSnap(100.f);
	const FVector Point(Snapped.X, Snapped.Y, Look.ImpactPoint.Z);
	FHitResult Floor;
	const bool bFloor = UKismetSystemLibrary::LineTraceSingle(this, Point + FVector(0.f, 0.f, 48.f),
		Point - FVector(0.f, 0.f, 48.f), SFVisibility(), false, Ignore, EDrawDebugTrace::None, Floor, true);

	OutFloorPoint = Floor.ImpactPoint;
	return bLook && bFloor && Floor.ImpactNormal.Z >= 0.92f && !Cast<ASFBuildBase>(Floor.GetActor());
}

/** Affiche l'aperçu et vérifie s'il y a la place. */
void ASFCharacter::ShowPrecisionGhost(const FVector& FloorPoint)
{
	if (!GhostMesh)
	{
		return;
	}
	const FRotator Current = PrecisionBuilding->GetActorRotation();
	GhostMesh->SetWorldLocationAndRotation(FloorPoint, FRotator(Current.Pitch, PrecisionYaw, Current.Roll), false,
		nullptr, ETeleportType::TeleportPhysics);

	// Remonte l'aperçu pour que sa base repose sur le sol.
	GhostMesh->UpdateBounds();
	const float Bottom = GhostMesh->Bounds.Origin.Z - GhostMesh->Bounds.BoxExtent.Z;
	GhostMesh->SetWorldLocation(FloorPoint + FVector(0.f, 0.f, FloorPoint.Z - Bottom + 1.75f), false, nullptr,
		ETeleportType::TeleportPhysics);
	GhostMesh->UpdateBounds();

	const FVector Origin = GhostMesh->Bounds.Origin;
	const TArray<AActor*> Ignore;
	FHitResult Hit;
	bPrecisionValid = !UKismetSystemLibrary::BoxTraceSingle(this, Origin, Origin + FVector(0.f, 0.f, 0.5f),
		GhostMesh->Bounds.BoxExtent - FVector(0.6f), FRotator::ZeroRotator, SFVisibility(), false, Ignore,
		EDrawDebugTrace::None, Hit, true);
	SetPrecisionGhostColor(bPrecisionValid);
	GhostMesh->SetVisibility(true);
}

/** Colore l'aperçu. */
void ASFCharacter::SetPrecisionGhostColor(bool bCanPlace)
{
	if (!GhostMesh)
	{
		return;
	}
	UMaterialInterface* Material = bCanPlace ? PrecisionValidMaterial : PrecisionBlockedMaterial;
	for (int32 Slot = 0; Slot < 3; ++Slot)
	{
		GhostMesh->SetMaterial(Slot, Material);
	}
}

/** Pose la construction à l'emplacement de l'aperçu. */
void ASFCharacter::PlacePrecisionBuilding()
{
	UpdatePrecisionBuild();
	if (bPrecisionValid && IsValid(PrecisionBuilding) && GhostMesh)
	{
		if (PrecisionBuilding->SetActorLocationAndRotation(GhostMesh->GetComponentLocation(),
			GhostMesh->GetComponentRotation(), false, nullptr, ETeleportType::TeleportPhysics))
		{
			ClearPrecisionBuilding();
		}
	}
}

/** Annule la sélection et réaffiche la construction. */
void ASFCharacter::ClearPrecisionBuilding()
{
	if (GhostMesh)
	{
		GhostMesh->SetVisibility(false);
	}
	bPrecisionValid = false;
	if (IsValid(PrecisionBuilding))
	{
		PrecisionBuilding->SetActorHiddenInGame(false);
		PrecisionBuilding->SetActorEnableCollision(true);
		PrecisionBuilding->SetActorTickEnabled(bPrecisionWasTicking);
		if (UStaticMeshComponent* Root = Cast<UStaticMeshComponent>(PrecisionBuilding->GetRootComponent()))
		{
			Root->SetSimulatePhysics(bPrecisionWasSimulating);
		}
	}
	PrecisionBuilding = nullptr;
}

/** Tourne la construction de 30 degrés. */
void ASFCharacter::RotatePrecisionBuilding()
{
	if (IsValid(PrecisionBuilding))
	{
		PrecisionYaw += 30.f;
	}
}
