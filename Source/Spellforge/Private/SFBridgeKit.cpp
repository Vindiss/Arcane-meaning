#include "SFBridgeKit.h"
#include "SFCharacter.h"
#include "SFSuspendedBridge.h"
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
}

/** Vrai si le joueur tient ce kit en main. */
bool ASFBridgeKit::IsInPlayerHands() const
{
	const ASFCharacter* Player = Cast<ASFCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	return Player && Player->GrabbedActor == this && Player->IsEquipped();
}

/** Vise une surface à peu près horizontale depuis la caméra ; faux si rien de posable. */
bool ASFBridgeKit::TraceAnchor(FVector& OutPoint) const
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
	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, Start + Camera->GetCameraRotation().Vector() * Range, ECC_Visibility, Params)
		|| Hit.ImpactNormal.Z < 0.7f)
	{
		return false;
	}
	OutPoint = Hit.ImpactPoint;
	return true;
}

/** Vrai si la distance et la pente entre les deux ancrages sont acceptées. */
bool ASFBridgeKit::IsSpanValid(const FVector& Start, const FVector& End) const
{
	const float Length = FVector::Dist(Start, End);
	const float Slope = FMath::RadiansToDegrees(FMath::Atan2(FMath::Abs(End.Z - Start.Z), FVector::Dist2D(Start, End)));
	return Length >= MinLength && Length <= MaxLength && Slope <= MaxSlope;
}

/** Clic gauche : pose le premier ancrage, puis le pont. */
void ASFBridgeKit::PrimaryUse()
{
	FVector Point;
	if (!TraceAnchor(Point) || !BridgeClass)
	{
		return;
	}
	if (!bHasStart)
	{
		StartAnchor = Point;
		PreviewEnd = Point;
		bHasStart = true;
		return;
	}
	if (!IsSpanValid(StartAnchor, Point))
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
	if (Preview)
	{
		Preview->Destroy();
		Preview = nullptr;
	}
}

/** Event : met à jour l'aperçu du pont tant que le premier ancrage est posé. */
void ASFBridgeKit::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bHasStart)
	{
		return;
	}
	if (!IsInPlayerHands())
	{
		Cancel();
		return;
	}
	FVector Point;
	const bool bValid = TraceAnchor(Point) && IsSpanValid(StartAnchor, Point);
	if (bValid != bAimValid)
	{
		bAimValid = bValid;
		OnAimChanged(bValid);
	}
	if (!Preview && BridgeClass)
	{
		Preview = GetWorld()->SpawnActor<ASFSuspendedBridge>(BridgeClass, StartAnchor, FRotator::ZeroRotator);
		PreviewEnd = StartAnchor;
	}
	if (Preview)
	{
		Preview->SetActorHiddenInGame(!bValid);
		if (bValid && !Point.Equals(PreviewEnd, 5.f))
		{
			PreviewEnd = Point;
			Preview->Build(StartAnchor, Point, false);
		}
	}
}

/** Event : supprime l'aperçu si le kit disparaît. */
void ASFBridgeKit::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Cancel();
	Super::EndPlay(EndPlayReason);
}
