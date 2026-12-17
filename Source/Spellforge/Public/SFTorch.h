// Torche (ancienne logique de BP_Torch).
#pragma once

#include "CoreMinimal.h"
#include "SFBuildBase.h"
#include "SFTorch.generated.h"

class USFPowerAudioComponent;

UCLASS()
class SPELLFORGE_API ASFTorch : public ASFBuildBase
{
	GENERATED_BODY()

public:
	ASFTorch();

	/** Event : met à jour la flamme quand l'état change. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : initialise la flamme. */
	virtual void BeginPlay() override;

private:
	/** Sons d'allumage, d'extinction et de combustion. */
	UPROPERTY(VisibleAnywhere, Category = "Audio")
	TObjectPtr<USFPowerAudioComponent> PowerAudio;

	/** Active ou coupe la flamme et sa lumière. */
	void UpdateFlameEffects();
};
