#include "SFPortalTeleportZone.h"
#include "SFPortal.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

/** Boîte de détection (le profil « OverlapAllDynamic » est posé dans le Blueprint du composant). */
USFPortalTeleportZone::USFPortalTeleportZone()
{
	BoxExtent = FVector(70.f, 40.f, 110.f);
}

/** Point qui sert à savoir de quel côté est l'acteur (la caméra pour le joueur). */
FVector USFPortalTeleportZone::GetReferencePoint(const AActor* Actor) const
{
	if (const APawn* Pawn = Cast<APawn>(Actor))
	{
		if (const APlayerController* Player = Cast<APlayerController>(Pawn->GetController()))
		{
			if (Player->PlayerCameraManager)
			{
				return Player->PlayerCameraManager->GetCameraLocation();
			}
		}
	}
	return Actor->GetActorLocation();
}

/** Vrai si ce point du monde est dans l'ouverture du portail. */
bool USFPortalTeleportZone::IsInsideOpening(const FVector& WorldPoint) const
{
	const FVector Local = GetOwner()->GetActorTransform().InverseTransformPositionNoScale(WorldPoint);
	return FMath::Abs(Local.X) <= OpeningHalfWidth && Local.Z >= OpeningBottom && Local.Z <= OpeningTop;
}

/** Suit les acteurs de la zone et téléporte ceux qui franchissent le plan (à appeler à chaque Tick). */
void USFPortalTeleportZone::UpdateTeleport()
{
	const ASFPortal* Portal = Cast<ASFPortal>(GetOwner());
	if (!Portal || !Portal->IsPortalOpen())
	{
		LastSide.Reset();
		return;
	}
	TSet<AActor*> Inside;
	GetOverlappingActors(Inside);
	for (auto It = LastSide.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || !Inside.Contains(It.Key().Get()))
		{
			It.RemoveCurrent();
		}
	}
	const FVector Origin = Portal->GetActorLocation();
	const FVector Normal = Portal->GetPortalNormal();
	for (AActor* Actor : Inside)
	{
		if (!Actor || Actor == Portal || Actor->GetAttachParentActor() ||
			!Actor->GetRootComponent() || Actor->GetRootComponent()->Mobility != EComponentMobility::Movable)
		{
			continue;
		}
		const FVector Point = GetReferencePoint(Actor);
		const float Side = FVector::DotProduct(Point - Origin, Normal);
		const float* Previous = LastSide.Find(Actor);
		// Le plan se traverse dans les deux sens : changement de signe entre deux images.
		const bool bCrossed = Previous && ((*Previous > 0.f && Side <= 0.f) || (*Previous < 0.f && Side >= 0.f));
		if (bCrossed && IsInsideOpening(Point) && TeleportActor(Actor))
		{
			LastSide.Remove(Actor);
			continue;
		}
		LastSide.Add(Actor, Side);
	}
}

/** Téléporte tout de suite un acteur vers la sortie, avec sa vitesse et son orientation. */
bool USFPortalTeleportZone::TeleportActor(AActor* Actor)
{
	ASFPortal* Portal = Cast<ASFPortal>(GetOwner());
	ASFPortal* Destination = Portal ? Portal->GetDestination() : nullptr;
	if (!Actor || !Destination)
	{
		return false;
	}
	const FQuat Turn = Portal->GetRotationToDestination();
	const FTransform NewTransform = Portal->ConvertTransformToDestination(Actor->GetActorTransform());
	Actor->SetActorTransform(NewTransform, false, nullptr, ETeleportType::TeleportPhysics);

	if (ACharacter* Character = Cast<ACharacter>(Actor))
	{
		if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
		{
			Movement->Velocity = Turn.RotateVector(Movement->Velocity);
		}
	}
	else if (UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Actor->GetRootComponent()))
	{
		if (Root->IsSimulatingPhysics())
		{
			Root->SetPhysicsLinearVelocity(Turn.RotateVector(Root->GetPhysicsLinearVelocity()));
			Root->SetPhysicsAngularVelocityInRadians(Turn.RotateVector(Root->GetPhysicsAngularVelocityInRadians()));
		}
	}
	if (const APawn* Pawn = Cast<APawn>(Actor))
	{
		if (APlayerController* Player = Cast<APlayerController>(Pawn->GetController()))
		{
			Player->SetControlRotation((Turn * Player->GetControlRotation().Quaternion()).Rotator());
			if (Player->PlayerCameraManager)
			{
				Player->PlayerCameraManager->SetGameCameraCutThisFrame();
			}
		}
	}
	OnActorTeleported.Broadcast(Actor, Portal, Destination);
	return true;
}
