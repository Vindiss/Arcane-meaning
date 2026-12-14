#include "SFMagicFire.h"
#include "SFComponentUtils.h"
#include "SFMineralBase.h"
#include "SFSmeltingDamage.h"
#include "Components/LightComponent.h"
#include "Kismet/GameplayStatics.h"

/** Event : initialise les effets. */
void ASFMagicFire::BeginPlay()
{
	Super::BeginPlay();
	bEquippable = false;
	LocationOffset = FVector::ZeroVector;
	UpdateFireEffects();
}

/** Event : met à jour les effets et fond les minerais à l'allumage. */
void ASFMagicFire::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const USceneComponent* Glow = SFFindComponent<USceneComponent>(this, TEXT("FireGlow"));
	if (Glow && bIsActive != Glow->IsVisible())
	{
		UpdateFireEffects();
	}

	// Comme dans le Blueprint : tant que le feu est allumé, les minerais fondables sont chauffés à chaque image.
	const UPrimitiveComponent* Fire = SFFindComponent<UPrimitiveComponent>(this, TEXT("Fire"));
	if (!bIsActive || !Fire)
	{
		return;
	}
	TArray<AActor*> Overlapping;
	Fire->GetOverlappingActors(Overlapping);
	for (AActor* Actor : Overlapping)
	{
		const ASFMineralBase* Mineral = Cast<ASFMineralBase>(Actor);
		if (Mineral && Mineral->bMeltable)
		{
			UGameplayStatics::ApplyDamage(Actor, SmeltPower, nullptr, this, USFSmeltingDamage::StaticClass());
		}
	}
}

/** Active ou coupe la flamme et sa lumière. */
void ASFMagicFire::UpdateFireEffects()
{
	if (UActorComponent* Flame = SFFindComponent<UActorComponent>(this, TEXT("BlueFire")))
	{
		if (bIsActive)
		{
			Flame->Activate(true);
		}
		else
		{
			Flame->Deactivate();
		}
	}
	if (USceneComponent* Glow = SFFindComponent<USceneComponent>(this, TEXT("FireGlow")))
	{
		Glow->SetVisibility(bIsActive);
	}
}
