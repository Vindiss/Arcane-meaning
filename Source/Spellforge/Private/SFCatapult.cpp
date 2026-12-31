#include "SFCatapult.h"
#include "SFComponentUtils.h"
#include "SFItemBase.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

ASFCatapult::ASFCatapult()
{
	bIsActive = true;
}

/** Event : retrouve le bras et le panier. */
void ASFCatapult::BeginPlay()
{
	Super::BeginPlay();
	Arm = SFFindComponent<USceneComponent>(this, TEXT("ArmMesh"));
	Basket = SFFindComponent<UPrimitiveComponent>(this, TEXT("BasketZone"));
	if (Arm)
	{
		ArmRest = Arm->GetRelativeRotation();
	}
}

/** Event : attend le chargement, lance et anime le bras. */
void ASFCatapult::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	SinceLaunch += DeltaSeconds;
	if (Arm && SinceLaunch <= ReloadTime + 0.2f)
	{
		// Coup sec vers l'avant, puis retour lent.
		constexpr float StrikeTime = 0.12f;
		const float Alpha = SinceLaunch < StrikeTime ? SinceLaunch / StrikeTime
			: 1.f - FMath::SmoothStep(StrikeTime, ReloadTime, SinceLaunch);
		Arm->SetRelativeRotation(FRotator(ArmRest.Pitch - ArmSwing * Alpha, ArmRest.Yaw, ArmRest.Roll));
	}

	const UStaticMeshComponent* Body = GetItemMeshComponent();
	// Une catapulte tenue ou libre ne tire pas : elle doit être figée en place.
	if (!bIsActive || !Basket || !Body || Body->IsSimulatingPhysics() || SinceLaunch < ReloadTime)
	{
		LoadedTime = 0.f;
		return;
	}
	TArray<UPrimitiveComponent*> Load;
	FindLoad(Load);
	if (Load.Num() == 0)
	{
		LoadedTime = 0.f;
		return;
	}
	LoadedTime += DeltaSeconds;
	if (Load.Num() >= FullLoad || LoadedTime >= LaunchDelay)
	{
		Launch(Load);
	}
}

/** Objets physiques présents dans le panier. */
void ASFCatapult::FindLoad(TArray<UPrimitiveComponent*>& OutLoad) const
{
	TArray<UPrimitiveComponent*> Inside;
	Basket->GetOverlappingComponents(Inside);
	for (UPrimitiveComponent* Component : Inside)
	{
		const AActor* Other = Component->GetOwner();
		if (Other && Other != this && Other->IsA<ASFItemBase>() && Component == Other->GetRootComponent()
			&& Component->IsSimulatingPhysics())
		{
			OutLoad.Add(Component);
		}
	}
}

/** Lance tout le contenu du panier. */
void ASFCatapult::Launch(const TArray<UPrimitiveComponent*>& Load)
{
	const FVector Direction = GetItemMeshComponent()->GetComponentQuat().RotateVector(FRotator(LaunchPitch, 0.f, 0.f).Vector());
	for (UPrimitiveComponent* Component : Load)
	{
		Component->SetPhysicsLinearVelocity(Direction * LaunchSpeed);
		Component->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	}
	LoadedTime = 0.f;
	SinceLaunch = 0.f;
	UGameplayStatics::PlaySoundAtLocation(this, LaunchSound, GetActorLocation(), FRotator::ZeroRotator, 0.8f,
		FMath::FRandRange(0.9f, 1.1f), 0.f, SoundAttenuation);
}
