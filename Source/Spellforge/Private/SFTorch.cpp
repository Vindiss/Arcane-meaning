#include "SFTorch.h"
#include "SFPowerAudioComponent.h"
#include "SFComponentUtils.h"
#include "Components/SceneComponent.h"

ASFTorch::ASFTorch()
{
	PowerAudio = CreateDefaultSubobject<USFPowerAudioComponent>(TEXT("PowerAudio"));
}

/** Event : initialise la flamme. */
void ASFTorch::BeginPlay()
{
	Super::BeginPlay();
	UpdateFlameEffects();
}

/** Event : met à jour la flamme quand l'état change. */
void ASFTorch::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const USceneComponent* Light = SFFindComponent<USceneComponent>(this, TEXT("FlameLight"));
	if (Light && bIsActive != Light->IsVisible())
	{
		UpdateFlameEffects();
	}
}

/** Active ou coupe la flamme et sa lumière. */
void ASFTorch::UpdateFlameEffects()
{
	if (UActorComponent* Flame = SFFindComponent<UActorComponent>(this, TEXT("FlameVFX")))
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
	if (USceneComponent* Light = SFFindComponent<USceneComponent>(this, TEXT("FlameLight")))
	{
		Light->SetVisibility(bIsActive);
	}
}
