#include "SFBridgeKit.h"
#include "SFCharacter.h"
#include "SFSuspendedBridge.h"
#include "SFElevator.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

/** Règle les temps de recharge et la classe de pont par défaut. */
ASFBridgeKit::ASFBridgeKit()
{
	// Un délai nul laisserait l'outil bloqué en recharge : toujours une valeur positive.
	Cooldown = 0.25f;
	Cooldown2 = 0.25f;
	BridgeClass = ASFSuspendedBridge::StaticClass();
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Disc(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	MarkerMesh = Disc.Object;
}

/** Vrai si le pont coupe le cylindre interdit, quelle que soit sa hauteur (l'ascenseur traverse tous les étages). */
bool ASFBridgeKit::CrossesElevatorPath(const FVector& Start, const FVector& End) const
{
	const float HalfWidth = BridgeClass ? GetDefault<ASFSuspendedBridge>(BridgeClass)->Width * 0.5f : 0.f;
	const float Limit = ElevatorClearRadius + HalfWidth;
	for (TActorIterator<ASFElevator> It(GetWorld()); It; ++It)
	{
		const FVector Center = It->GetActorLocation();
		const FVector Flat(Center.X, Center.Y, 0.f);
		if (FMath::PointDistToSegment(Flat, FVector(Start.X, Start.Y, 0.f), FVector(End.X, End.Y, 0.f)) < Limit)
		{
			return true;
		}
	}
	return false;
}

/** Crée le repère et le message, placés en coordonnées monde et sans collision. */
void ASFBridgeKit::CreateMarker()
{
	if (Marker)
	{
		return;
	}
	Marker = NewObject<UStaticMeshComponent>(this, TEXT("AimMarker"));
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Marker->SetCastShadow(false);
	Marker->SetUsingAbsoluteLocation(true);
	Marker->SetUsingAbsoluteRotation(true);
	Marker->SetUsingAbsoluteScale(true);
	Marker->SetupAttachment(GetRootComponent());
	Marker->RegisterComponent();
	Marker->SetStaticMesh(MarkerMesh);

	Label = NewObject<UTextRenderComponent>(this, TEXT("AimLabel"));
	Label->SetUsingAbsoluteLocation(true);
	Label->SetUsingAbsoluteRotation(true);
	Label->SetUsingAbsoluteScale(true);
	Label->SetupAttachment(GetRootComponent());
	Label->RegisterComponent();
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetTextRenderColor(FColor(255, 80, 60));
}

/** Cache le repère et le message. */
void ASFBridgeKit::HideMarker()
{
	if (Marker)
	{
		Marker->SetVisibility(false);
		Label->SetVisibility(false);
	}
}

/** Pose le repère à plat sur la surface visée et le colore selon le résultat. */
void ASFBridgeKit::UpdateMarker(const FHitResult& Hit, bool bValid, bool bBlocked)
{
	CreateMarker();
	if (const UStaticMesh* Mesh = Marker->GetStaticMesh())
	{
		Marker->SetWorldScale3D(MarkerSize / Mesh->GetBoundingBox().GetSize().ComponentMax(FVector(1.f)));
	}
	Marker->SetWorldLocationAndRotation(Hit.ImpactPoint + Hit.ImpactNormal * MarkerSize.Z * 0.5f,
		FRotationMatrix::MakeFromZ(Hit.ImpactNormal).ToQuat());
	Marker->SetMaterial(0, bValid ? ValidMaterial : RefusedMaterial);
	Marker->SetVisibility(true);

	Label->SetVisibility(bBlocked);
	if (bBlocked)
	{
		const FVector Position = Hit.ImpactPoint + FVector(0.f, 0.f, 70.f);
		Label->SetText(BlockedText);
		Label->SetWorldSize(TextSize);
		// Le message fait toujours face au joueur.
		if (const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
		{
			Label->SetWorldLocationAndRotation(Position, FRotator(0.f, (Camera->GetCameraLocation() - Position).Rotation().Yaw, 0.f));
		}
	}
}

/** Vrai si le joueur tient ce kit en main. */
bool ASFBridgeKit::IsInPlayerHands() const
{
	const ASFCharacter* Player = Cast<ASFCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	return Player && Player->GrabbedActor == this && Player->IsEquipped();
}

/** Lance la visée depuis la caméra, en ignorant le joueur et l'aperçu. */
bool ASFBridgeKit::TraceAim(FHitResult& OutHit) const
{
	const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Camera)
	{
		return false;
	}
	const FVector Start = Camera->GetCameraLocation();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SFBridgeAnchor), false, this);
	Params.AddIgnoredActor(UGameplayStatics::GetPlayerPawn(this, 0));
	if (Preview)
	{
		Params.AddIgnoredActor(Preview);
	}
	return GetWorld()->LineTraceSingleByChannel(OutHit, Start, Start + Camera->GetCameraRotation().Vector() * Range, ECC_Visibility, Params);
}

/** Vrai si la distance et la pente entre les deux ancrages sont acceptées. */
bool ASFBridgeKit::IsSpanValid(const FVector& Start, const FVector& End) const
{
	const float Length = FVector::Dist(Start, End);
	const float Slope = FMath::RadiansToDegrees(FMath::Atan2(FMath::Abs(End.Z - Start.Z), FVector::Dist2D(Start, End)));
	return Length >= MinLength && Length <= MaxLength && Slope <= MaxSlope;
}

/** Clic gauche : pose le premier ancrage, puis le pont ; rien n'est posé ni consommé en cas de refus. */
void ASFBridgeKit::PrimaryUse()
{
	FHitResult Hit;
	if (!TraceAim(Hit) || Hit.ImpactNormal.Z < 0.7f || !BridgeClass)
	{
		return;
	}
	const FVector Point = Hit.ImpactPoint;
	if (!bHasStart)
	{
		if (CrossesElevatorPath(Point, Point))
		{
			return;
		}
		StartAnchor = Point;
		PreviewEnd = Point;
		bHasStart = true;
		return;
	}
	if (!IsSpanValid(StartAnchor, Point) || CrossesElevatorPath(StartAnchor, Point))
	{
		return;
	}
	ASFSuspendedBridge* Bridge = GetWorld()->SpawnActor<ASFSuspendedBridge>(BridgeClass, StartAnchor, FRotator::ZeroRotator);
	if (!Bridge)
	{
		return;
	}
	Bridge->Build(StartAnchor, Point, true);
	Bridge->NotifyBuilt();

	// Le kit est consommé : il quitte la main puis disparaît.
	if (ASFCharacter* Player = Cast<ASFCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		if (Player->GrabbedActor == this)
		{
			Player->UnEquip(false);
		}
	}
	Destroy();
}

/** Clic droit : annule le premier ancrage. */
void ASFBridgeKit::SecondaryUse()
{
	Cancel();
}

/** Oublie le premier ancrage et détruit l'aperçu. */
void ASFBridgeKit::Cancel()
{
	bHasStart = false;
	bAimValid = false;
	bPreviewRefused = false;
	HideMarker();
	if (Preview)
	{
		Preview->Destroy();
		Preview = nullptr;
	}
}

/** Event : tant que le kit est en main, affiche le repère de visée puis l'aperçu du pont. */
void ASFBridgeKit::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!IsInPlayerHands())
	{
		if (bHasStart || (Marker && Marker->IsVisible()))
		{
			Cancel();
		}
		return;
	}
	FHitResult Hit;
	const bool bHit = TraceAim(Hit);
	const FVector Point = Hit.ImpactPoint;
	const bool bFlat = bHit && Hit.ImpactNormal.Z >= 0.7f;
	const bool bBlocked = bHit && CrossesElevatorPath(bHasStart ? StartAnchor : Point, Point);
	const bool bSpan = bHasStart && bFlat && IsSpanValid(StartAnchor, Point);
	const bool bValid = bFlat && !bBlocked && (!bHasStart || bSpan);
	if (bHit)
	{
		UpdateMarker(Hit, bValid, bBlocked);
	}
	else
	{
		HideMarker();
	}
	if (bValid != bAimValid)
	{
		bAimValid = bValid;
		OnAimChanged(bValid);
	}
	if (!bHasStart)
	{
		return;
	}
	// Aperçu : normal si le pont est posable, rouge s'il coupe le trajet de l'ascenseur, caché sinon.
	const bool bRefused = bSpan && bBlocked;
	if (Preview && bRefused != bPreviewRefused)
	{
		Preview->Destroy();
		Preview = nullptr;
	}
	bPreviewRefused = bRefused;
	const bool bShow = bValid || bRefused;
	if (!Preview && bShow && BridgeClass)
	{
		Preview = GetWorld()->SpawnActor<ASFSuspendedBridge>(BridgeClass, StartAnchor, FRotator::ZeroRotator);
		PreviewEnd = StartAnchor;
	}
	if (Preview)
	{
		Preview->SetActorHiddenInGame(!bShow);
		if (bShow && !Point.Equals(PreviewEnd, 5.f))
		{
			PreviewEnd = Point;
			Preview->Build(StartAnchor, Point, false);
			if (bRefused)
			{
				TInlineComponentArray<UInstancedStaticMeshComponent*> Parts(Preview);
				for (UInstancedStaticMeshComponent* Part : Parts)
				{
					for (int32 Slot = 0; Slot < Part->GetNumMaterials(); ++Slot)
					{
						Part->SetMaterial(Slot, RefusedMaterial);
					}
				}
			}
		}
	}
}

/** Event : supprime l'aperçu si le kit disparaît. */
void ASFBridgeKit::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Cancel();
	Super::EndPlay(EndPlayReason);
}
