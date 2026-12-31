#include "SFBounceRune.h"
#include "SFComponentUtils.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

ASFBounceRune::ASFBounceRune()
{
	bIsActive = true;
}

/** Event : retrouve la zone de rebond. */
void ASFBounceRune::BeginPlay()
{
	Super::BeginPlay();
	Trigger = SFFindComponent<UPrimitiveComponent>(this, TEXT("BounceZone"));
}

/** Event : fait rebondir ce qui touche la zone. */
void ASFBounceRune::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UStaticMeshComponent* Plate = GetItemMeshComponent();
	// Une rune tenue ou libre ne pousse rien : elle doit être figée en place.
	if (!bIsActive || !Trigger || !Plate || Plate->IsSimulatingPhysics())
	{
		return;
	}
	const FVector Axis = Plate->GetUpVector();
	TArray<UPrimitiveComponent*> Touching;
	Trigger->GetOverlappingComponents(Touching);
	bool bBounced = false;
	for (UPrimitiveComponent* Component : Touching)
	{
		AActor* Other = Component->GetOwner();
		if (!Other || Other == this)
		{
			continue;
		}
		ACharacter* Character = Cast<ACharacter>(Other);
		const bool bPlayer = Character && Component == Character->GetCapsuleComponent();
		if (!bPlayer && (!Component->IsSimulatingPhysics() || Component != Other->GetRootComponent()))
		{
			continue;
		}
		const FVector Velocity = bPlayer ? Character->GetVelocity() : Component->GetPhysicsLinearVelocity();
		const float Along = FVector::DotProduct(Velocity, Axis);
		// Déjà en train de repartir : le rebond a eu lieu.
		if (Along > BounceSpeed * 0.5f)
		{
			continue;
		}
		const FVector Result = (Velocity - Axis * Along) * KeptSpeed + Axis * BounceSpeed;
		if (bPlayer)
		{
			Character->LaunchCharacter(Result, true, true);
		}
		else
		{
			Component->SetPhysicsLinearVelocity(Result);
		}
		bBounced = true;
	}
	if (bBounced)
	{
		UGameplayStatics::PlaySoundAtLocation(this, BounceSound, GetActorLocation(), FRotator::ZeroRotator, 0.6f,
			FMath::FRandRange(0.9f, 1.15f), 0.f, SoundAttenuation);
	}
}
