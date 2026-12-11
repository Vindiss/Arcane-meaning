// SpellForge - prise, rotation et lancer d'objets (sf-02).

#include "Player/SFGrabComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Core/SFGameplayTags.h"
#include "Core/SFGrabbable.h"
#include "GameFramework/Pawn.h"
#include "Player/SFPickaxe.h"
#include "Player/SFPlayerStatics.h"

USFGrabComponent::USFGrabComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

bool USFGrabComponent::TryGrab(UPrimitiveComponent* HitComponent)
{
	AActor* Target = HitComponent ? HitComponent->GetOwner() : nullptr;
	if (IsCarryingObject() || !IsValid(Target) || !Target->Implements<USFGrabbable>() || !ISFGrabbable::Execute_CanBeGrabbed(Target))
	{
		return false;
	}

	// Un outil s'attache lui-même à la main dans OnGrabbed : ni physique, ni PhysicsHandle.
	if (Target->IsA<ASFPickaxe>())
	{
		HeldActor = Target;
		HeldComponent = Cast<UPrimitiveComponent>(Target->GetRootComponent());
		bHolding = true;
		bHeldAsTool = true;
		CancelThrowCharge();
		ISFGrabbable::Execute_OnGrabbed(Target, GetOwner());
		OnObjectGrabbed.Broadcast(Target);
		return true;
	}

	// L'objet est prévenu avant la prise : il peut activer sa physique à ce moment-là.
	ISFGrabbable::Execute_OnGrabbed(Target, GetOwner());

	UPrimitiveComponent* Component = HitComponent->IsSimulatingPhysics()
		? HitComponent
		: Cast<UPrimitiveComponent>(Target->GetRootComponent());
	if (!Component || !Component->IsSimulatingPhysics())
	{
		ISFGrabbable::Execute_OnGrabReleased(Target, FVector::ZeroVector);
		return false;
	}

	HeldActor = Target;
	HeldComponent = Component;
	bHolding = true;
	BreakTimer = 0.f;
	CancelThrowCharge();

	PreviousPawnResponse = Component->GetCollisionResponseToChannel(ECC_Pawn);
	Component->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

	if (const APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		FVector ViewLocation;
		FRotator ViewRotation;
		SFPlayer::GetViewPoint(Pawn, ViewLocation, ViewRotation);
		HeldRelativeRotation = ViewRotation.Quaternion().Inverse() * Component->GetComponentQuat();
	}

	GrabComponentAtLocationWithRotation(Component, NAME_None, Component->GetCenterOfMass(), Component->GetComponentRotation());

	OnObjectGrabbed.Broadcast(Target);
	return true;
}

void USFGrabComponent::DropObject()
{
	if (IsCarryingObject())
	{
		ReleaseHeld(FVector::ZeroVector);
	}
}

void USFGrabComponent::ThrowObject(float ChargeRatio)
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!IsCarryingObject() || !Pawn)
	{
		return;
	}
	if (bHeldAsTool)
	{
		DropObject();
		return;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	SFPlayer::GetViewPoint(Pawn, ViewLocation, ViewRotation);

	const int32 Level = SFPlayer::GetUpgradeLevel(this, SFGameplayTags::Upgrade_Throw_Power);
	const float Speed = ComputeThrowSpeed(ChargeRatio, Level, HeldComponent->GetMass());
	ReleaseHeld(ViewRotation.Vector() * Speed);
}

float USFGrabComponent::ComputeThrowSpeed(float ChargeRatio, int32 UpgradeLevel, float Mass) const
{
	const float BaseSpeed = FMath::Lerp(MinThrowSpeed, MaxThrowSpeed, FMath::Clamp(ChargeRatio, 0.f, 1.f));
	const float Power = SFPlayer::ValueForLevel(ThrowPowerByUpgradeLevel, UpgradeLevel, 1.f);
	const float SafeReference = FMath::Max(ReferenceMass, UE_KINDA_SMALL_NUMBER);
	const float MassFactor = FMath::Pow(SafeReference / FMath::Max(Mass, SafeReference), MassInfluence);
	return BaseSpeed * Power * MassFactor;
}

void USFGrabComponent::StartThrowCharge()
{
	if (IsCarryingObject())
	{
		bReleaseHeldDown = true;
		ReleaseHoldTime = 0.f;
	}
}

void USFGrabComponent::AdvanceThrowCharge(float DeltaTime)
{
	if (!bReleaseHeldDown)
	{
		return;
	}

	const bool bWasCharging = IsChargingThrow();
	ReleaseHoldTime += DeltaTime;
	if (!bWasCharging && IsChargingThrow())
	{
		OnThrowChargeStarted.Broadcast();
	}
}

void USFGrabComponent::FinishThrowCharge()
{
	if (!bReleaseHeldDown)
	{
		return;
	}

	const bool bThrow = IsChargingThrow();
	const float Ratio = GetThrowChargeRatio();
	CancelThrowCharge();

	if (bThrow)
	{
		ThrowObject(Ratio);
	}
	else
	{
		DropObject();
	}
}

void USFGrabComponent::CancelThrowCharge()
{
	bReleaseHeldDown = false;
	ReleaseHoldTime = 0.f;
}

void USFGrabComponent::AddRotationInput(const FVector2D& Delta)
{
	if (!IsCarryingObject() || bHeldAsTool)
	{
		return;
	}

	// Rotations appliquées dans le repère de la vue : horizontal autour de la verticale, vertical autour de l'axe droit.
	const FQuat Yaw(FVector::UpVector, FMath::DegreesToRadians(-Delta.X * RotationDegreesPerInput));
	const FQuat Pitch(FVector::RightVector, FMath::DegreesToRadians(Delta.Y * RotationDegreesPerInput));
	HeldRelativeRotation = (Yaw * Pitch * HeldRelativeRotation).GetNormalized();
}

bool USFGrabComponent::IsCarryingObject() const
{
	return IsValid(HeldActor) && IsValid(HeldComponent);
}

bool USFGrabComponent::IsCarryingTool() const
{
	return bHeldAsTool && IsCarryingObject();
}

AActor* USFGrabComponent::GetHeldActor() const
{
	return IsCarryingObject() ? HeldActor.Get() : nullptr;
}

bool USFGrabComponent::IsChargingThrow() const
{
	return bReleaseHeldDown && !bHeldAsTool && ReleaseHoldTime >= TapDuration;
}

float USFGrabComponent::GetThrowChargeRatio() const
{
	if (!IsChargingThrow())
	{
		return 0.f;
	}
	return FMath::Clamp((ReleaseHoldTime - TapDuration) / FMath::Max(FullChargeDuration, UE_KINDA_SMALL_NUMBER), 0.f, 1.f);
}

void USFGrabComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	// Objet détruit (vendu, consommé) ou rendu non physique (figé, stabilisé) : la prise est abandonnée.
	if (bHolding && (!IsCarryingObject() || (!bHeldAsTool && !HeldComponent->IsSimulatingPhysics())))
	{
		ReleaseHeld(FVector::ZeroVector);
	}

	AdvanceThrowCharge(DeltaTime);

	FVector TargetLocation;
	FRotator TargetRotation;
	if (IsCarryingObject() && !bHeldAsTool && ComputeTarget(TargetLocation, TargetRotation))
	{
		SetTargetLocationAndRotation(TargetLocation, TargetRotation);

		const bool bTooFar = FVector::DistSquared(HeldComponent->GetCenterOfMass(), TargetLocation) > FMath::Square(BreakDistance);
		BreakTimer = bTooFar ? BreakTimer + DeltaTime : 0.f;
		if (BreakTimer > BreakDelay)
		{
			ReleaseHeld(FVector::ZeroVector);
		}
	}

	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

bool USFGrabComponent::ComputeTarget(FVector& OutLocation, FRotator& OutRotation) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !HeldComponent)
	{
		return false;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	SFPlayer::GetViewPoint(Pawn, ViewLocation, ViewRotation);

	const float Distance = FMath::Max(HoldDistance, HeldComponent->Bounds.SphereRadius + HeldSurfaceClearance);
	OutLocation = ViewLocation + ViewRotation.Vector() * Distance;
	OutRotation = (ViewRotation.Quaternion() * HeldRelativeRotation).Rotator();
	return true;
}

void USFGrabComponent::ReleaseHeld(const FVector& Velocity)
{
	AActor* ReleasedActor = IsValid(HeldActor) ? HeldActor.Get() : nullptr;
	// Un outil gère lui-même sa sortie de la main dans OnGrabReleased : aucune physique à rétablir ici.
	UPrimitiveComponent* ReleasedComponent = !bHeldAsTool && IsValid(HeldComponent) ? HeldComponent.Get() : nullptr;

	// L'état est vidé avant les notifications : un écouteur peut saisir un autre objet immédiatement.
	HeldActor = nullptr;
	HeldComponent = nullptr;
	bHolding = false;
	bHeldAsTool = false;
	BreakTimer = 0.f;
	CancelThrowCharge();
	ReleaseComponent();

	if (ReleasedComponent)
	{
		ReleasedComponent->SetCollisionResponseToChannel(ECC_Pawn, PreviousPawnResponse);
		if (ReleasedComponent->IsSimulatingPhysics())
		{
			if (!Velocity.IsZero())
			{
				ReleasedComponent->SetUseCCD(true);
			}
			ReleasedComponent->SetPhysicsLinearVelocity(Velocity);
			ReleasedComponent->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		}
	}

	if (ReleasedActor && ReleasedActor->Implements<USFGrabbable>())
	{
		ISFGrabbable::Execute_OnGrabReleased(ReleasedActor, Velocity);
	}

	OnObjectReleased.Broadcast(ReleasedActor, Velocity);
}
