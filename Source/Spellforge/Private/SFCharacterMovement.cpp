#include "SFCharacterMovement.h"
#include "Components/CapsuleComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "PhysicsEngine/BodyInstance.h"

namespace
{
	/** Distance (cm) autour du joueur où les objets libres sont repérés. */
	constexpr float GLooseObjectReach = 120.f;
}

/** Event : retire la capsule de la simulation physique. */
void USFCharacterMovement::BeginPlay()
{
	Super::BeginPlay();
	// Dans la simulation, la capsule est un bloc impossible à arrêter : c'est elle qui éjectait les objets touchés.
	// En requête seule, le joueur reste bloqué par les murs et détecté par les zones, mais ne percute plus rien.
	if (UpdatedPrimitive)
	{
		UpdatedPrimitive->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}
}

/** Event : repère les objets libres proches avant de déplacer le joueur. */
void USFCharacterMovement::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	UpdateLooseObjects();
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

/** Corps simulé auquel appartient ce composant, ou nul s'il ne bouge pas librement. */
FBodyInstance* USFCharacterMovement::GetLooseBody(const UPrimitiveComponent* Component)
{
	FBodyInstance* Body = Component ? Component->GetBodyInstance() : nullptr;
	return Body && Body->IsInstanceSimulatingPhysics() ? Body : nullptr;
}

/** Vrai si le joueur se tient sur cet acteur. */
bool USFCharacterMovement::IsStandingOn(const AActor* Actor) const
{
	const UPrimitiveComponent* Base = GetMovementBase();
	return Base && Actor && Base->GetOwner() == Actor;
}

/** Vrai si le support actuel est un objet libre. */
bool USFCharacterMovement::IsBaseLoose() const
{
	return GetLooseBody(GetMovementBase()) != nullptr;
}

/** Vrai si le joueur doit traverser ce corps : sa demi-largeur, sans compter sa plus grande longueur, est petite. */
bool USFCharacterMovement::IsSmall(const FBodyInstance& Body) const
{
	const UPrimitiveComponent* Component = Body.OwnerComponent.Get();
	if (!Component)
	{
		return false;
	}
	const FVector Extent = Component->CalcBounds(FTransform(FQuat::Identity, FVector::ZeroVector, Component->GetComponentScale())).BoxExtent;
	return Extent.X + Extent.Y + Extent.Z - Extent.GetMax() - Extent.GetMin() < SmallObjectSize;
}

/** Amène la vitesse du corps à cette valeur dans cette direction, sans jamais le freiner. */
void USFCharacterMovement::RaiseSpeed(FBodyInstance& Body, const FVector& Direction, float Speed)
{
	const float Missing = Speed - static_cast<float>(Body.GetUnrealWorldVelocity() | Direction);
	if (Missing > 0.f)
	{
		Body.AddImpulse(Direction * Missing, true);
	}
}

/** Met à jour la liste des petits objets traversés et écarte ce qui touche le joueur. */
void USFCharacterMovement::UpdateLooseObjects()
{
	UCapsuleComponent* Capsule = CharacterOwner ? CharacterOwner->GetCapsuleComponent() : nullptr;
	if (!Capsule || !GetWorld())
	{
		return;
	}
	const FVector Center = Capsule->GetComponentLocation();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Radius, HalfHeight);

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(SFLooseObjects), false, CharacterOwner);
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity,
		FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllDynamicObjects),
		FCollisionShape::MakeCapsule(Radius + GLooseObjectReach, HalfHeight + GLooseObjectReach), Params);

	TSet<TWeakObjectPtr<UPrimitiveComponent>> Small;
	TSet<const FBodyInstance*> Done;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		UPrimitiveComponent* Component = Overlap.GetComponent();
		FBodyInstance* Body = GetLooseBody(Component);
		// Un objet porté ignore déjà le joueur : rien à faire.
		if (!Body || Component->GetCollisionResponseToChannel(ECC_Pawn) != ECR_Block)
		{
			continue;
		}
		const bool bSmall = IsSmall(*Body);
		if (bSmall)
		{
			Small.Add(Component);
		}
		if (Done.Contains(Body) || (!bSmall && IsStandingOn(Component->GetOwner()))
			|| !Component->OverlapComponent(Center, FQuat::Identity, Shape))
		{
			continue;
		}
		Done.Add(Body);
		// Petit objet : écarté seulement quand le joueur avance. Gros objet : il ne doit jamais rester dans le joueur.
		const FVector Walk = Velocity.GetSafeNormal2D();
		if (bSmall && Velocity.Size2D() < 50.f)
		{
			continue;
		}
		const FVector Away = (Body->GetCOMPosition() - Center).GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
		RaiseSpeed(*Body, bSmall ? (Away + Walk * 0.5f).GetSafeNormal2D(UE_SMALL_NUMBER, Away) : Away, bSmall ? NudgeSpeed : PushSpeed);
	}

	for (const TWeakObjectPtr<UPrimitiveComponent>& Old : Ignored)
	{
		if (Old.IsValid() && !Small.Contains(Old))
		{
			Capsule->IgnoreComponentWhenMoving(Old.Get(), false);
		}
	}
	for (const TWeakObjectPtr<UPrimitiveComponent>& New : Small)
	{
		if (!Ignored.Contains(New))
		{
			Capsule->IgnoreComponentWhenMoving(New.Get(), true);
		}
	}
	Ignored = MoveTemp(Small);
}

/** Suit le support, mais un objet libre qui tourne ne fait pas tourner la caméra. */
void USFCharacterMovement::UpdateBasedMovement(float DeltaSeconds)
{
	const bool bWasIgnoring = bIgnoreBaseRotation;
	bIgnoreBaseRotation = bWasIgnoring || IsBaseLoose();
	Super::UpdateBasedMovement(DeltaSeconds);
	bIgnoreBaseRotation = bWasIgnoring;
}

/** Vitesse gardée en quittant le support : aucune si c'est un objet libre. */
FVector USFCharacterMovement::GetImpartedMovementBaseVelocity() const
{
	return IsBaseLoose() ? FVector::ZeroVector : Super::GetImpartedMovementBaseVelocity();
}

/** Pousse un gros objet à vitesse limitée, quelle que soit sa masse. */
void USFCharacterMovement::ApplyImpactPhysicsForces(const FHitResult& Impact, const FVector& ImpactAcceleration,
	const FVector& ImpactVelocity)
{
	const UPrimitiveComponent* Component = Impact.GetComponent();
	FBodyInstance* Body = GetLooseBody(Component);
	if (!Impact.bBlockingHit || !Body || IsStandingOn(Component->GetOwner()))
	{
		return;
	}
	// Le dessus d'un objet ne se pousse pas : seulement ses côtés, et seulement si le joueur avance vers lui.
	const FVector Direction = -Impact.ImpactNormal.GetSafeNormal2D();
	if (FMath::Abs(Impact.ImpactNormal.Z) > 0.7f || (Acceleration.GetSafeNormal2D() | Direction) < 0.3f)
	{
		return;
	}
	const float Heavy = PushFullSpeedMass / FMath::Max(Body->GetBodyMass(), 1.f);
	RaiseSpeed(*Body, Direction, PushSpeed * FMath::Min(Heavy, 1.f));
}
