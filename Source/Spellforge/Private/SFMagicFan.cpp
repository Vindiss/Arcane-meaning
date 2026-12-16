#include "SFMagicFan.h"
#include "SFComponentUtils.h"
#include "Components/ArrowComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"

/** Event : le ventilateur est équipable. */
void ASFMagicFan::BeginPlay()
{
	Super::BeginPlay();
	bEquippable = true;
	RotationOffset = FRotator(0.f, -90.f, 0.f);
	LocationOffset = FVector::ZeroVector;
}

/** Event : sons, puis poussée des objets et du joueur dans le souffle. */
void ASFMagicFan::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateRunAudio();
	UpdateWindEffects();
	ApplyWind(DeltaSeconds);
}

/** Pousse les objets physiques et le joueur présents dans la zone « Capsule ». */
void ASFMagicFan::ApplyWind(float DeltaSeconds)
{
	const UArrowComponent* Arrow = SFFindComponent<UArrowComponent>(this, TEXT("Arrow"));
	const UCapsuleComponent* Zone = SFFindComponent<UCapsuleComponent>(this, TEXT("Capsule"));
	const UStaticMeshComponent* Mesh = GetItemMeshComponent();
	FVector Drift = FVector::ZeroVector;
	if (bIsActive && Arrow && Zone && Mesh)
	{
		const FVector Direction = Arrow->GetForwardVector();
		const FVector Source = Mesh->Bounds.Origin;
		// La portée suit la zone réglée dans le Blueprint.
		const float Range = FMath::Max(FVector::DotProduct(Zone->GetComponentLocation() - Source, Direction)
			+ Zone->GetScaledCapsuleHalfHeight(), 1.f);
		// Le porteur du ventilateur ne se pousse pas lui-même.
		const USceneComponent* HeldBy = Mesh->GetAttachParent();
		const AActor* Holder = HeldBy ? HeldBy->GetOwner() : nullptr;

		TArray<UPrimitiveComponent*> Overlapping;
		Zone->GetOverlappingComponents(Overlapping);
		for (UPrimitiveComponent* Component : Overlapping)
		{
			AActor* Other = Component->GetOwner();
			if (!Other || Other == this || Other == Holder)
			{
				continue;
			}
			ACharacter* Character = Cast<ACharacter>(Other);
			const bool bPlayer = Character && Component == Character->GetCapsuleComponent();
			if ((!bPlayer && !Component->IsSimulatingPhysics()) || !IsExposed(Component))
			{
				continue;
			}
			const float Along = FVector::DotProduct(Component->Bounds.Origin - Source, Direction);
			const float Strength = 1.f - WindForceFalloff * FMath::Clamp(Along / Range, 0.f, 1.f);
			const float AirSpeed = WindSpeed * Strength;

			if (!bPlayer)
			{
				if (FVector::DotProduct(Component->GetPhysicsLinearVelocity(), Direction) < AirSpeed)
				{
					// Les objets légers partent plus vite, les lourds résistent.
					const float Weight = FMath::Clamp(100.f / FMath::Max(Component->GetMass(), 1.f), 0.15f, 1.5f);
					Component->AddForce(Direction * WindAcceleration * Strength * Weight, NAME_None, true);
				}
				continue;
			}

			UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
			PushedPlayer = Character;
			const FVector Acceleration = Direction * WindAcceleration * Strength;
			// Un souffle vers le haut plus fort que la gravité soulève le joueur.
			if (Movement->IsMovingOnGround() && Acceleration.Z > -Movement->GetGravityZ())
			{
				Movement->SetMovementMode(MOVE_Falling);
			}
			if (Movement->IsFalling())
			{
				if (FVector::DotProduct(Movement->Velocity, Direction) < AirSpeed)
				{
					Movement->Velocity += Acceleration * DeltaSeconds;
				}
			}
			else
			{
				Drift = FVector(Direction.X, Direction.Y, 0.f) * PlayerPushSpeed * Strength;
			}
		}
	}
	DriftPlayer(Drift, DeltaSeconds);
}

/** Vrai si rien de fixe ne coupe le souffle entre le ventilateur et ce composant. */
bool ASFMagicFan::IsExposed(const UPrimitiveComponent* Target) const
{
	FHitResult Hit;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(SFMagicFanWind), false, this);
	Query.AddIgnoredActor(Target->GetOwner());
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, GetItemMeshComponent()->Bounds.Origin,
		Target->Bounds.Origin, ECC_Visibility, Query);
	// Un objet libre ne fait pas écran : seuls les murs et les constructions fixes arrêtent le vent.
	return !bHit || (Hit.GetComponent() && Hit.GetComponent()->IsSimulatingPhysics());
}

/** Fait glisser le joueur au sol, avec un peu d'inertie à l'entrée et à la sortie du vent. */
void ASFMagicFan::DriftPlayer(const FVector& TargetDrift, float DeltaSeconds)
{
	ACharacter* Player = PushedPlayer.Get();
	if (!Player)
	{
		return;
	}
	UCharacterMovementComponent* Movement = Player->GetCharacterMovement();
	if (!Movement->IsMovingOnGround())
	{
		PlayerDrift = FVector::ZeroVector;
		return;
	}
	PlayerDrift = FMath::VInterpTo(PlayerDrift, TargetDrift, DeltaSeconds, 6.f);
	if (PlayerDrift.SizeSquared() < 1.f)
	{
		PlayerDrift = FVector::ZeroVector;
		if (TargetDrift.IsZero())
		{
			PushedPlayer.Reset();
		}
		return;
	}
	const FVector Delta = PlayerDrift * DeltaSeconds;
	FHitResult Hit;
	Movement->SafeMoveUpdatedComponent(Delta, Player->GetActorQuat(), true, Hit);
	if (Hit.IsValidBlockingHit())
	{
		static_cast<UMovementComponent*>(Movement)->SlideAlongSurface(Delta, 1.f - Hit.Time, Hit.Normal, Hit, true);
	}
}

/** Event : clic gauche quand le ventilateur est équipé, allume ou éteint. */
void ASFMagicFan::UseToolPrimary()
{
	bIsActive = !bIsActive;
	UKismetSystemLibrary::PrintString(this, bIsActive ? TEXT("Ventilo ON") : TEXT("Ventilo OFF"));
}

/** Allume ou coupe l'effet de vent (composant « WindVFX ») selon l'état du ventilateur. */
void ASFMagicFan::UpdateWindEffects()
{
	UActorComponent* Wind = SFFindComponent<UActorComponent>(this, TEXT("WindVFX"));
	if (Wind && bIsActive != Wind->IsActive())
	{
		if (bIsActive)
		{
			Wind->Activate(true);
		}
		else
		{
			Wind->Deactivate();
		}
	}
}

/** Joue les sons quand l'état change. */
void ASFMagicFan::UpdateRunAudio()
{
	if (bIsActive != bPrevActive)
	{
		UGameplayStatics::PlaySoundAtLocation(this, bIsActive ? PowerOnSound : PowerOffSound, GetActorLocation(),
			FRotator::ZeroRotator, 0.6f, 1.f, 0.f, MachineAttenuation);
		if (bIsActive)
		{
			RunAudio = UGameplayStatics::SpawnSoundAttached(LoopSound, GetItemMeshComponent(), NAME_None,
				FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true, 0.25f, 1.f, 0.f,
				MachineAttenuation);
		}
		else if (IsValid(RunAudio))
		{
			RunAudio->Stop();
		}
	}
	bPrevActive = bIsActive;
}
