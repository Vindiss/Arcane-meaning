// Torche (ancienne logique de BP_Torch).
#pragma once

#include "CoreMinimal.h"
#include "SFBuildBase.h"
#include "SFTorch.generated.h"

UCLASS()
class SPELLFORGE_API ASFTorch : public ASFBuildBase
{
	GENERATED_BODY()

public:
	/** Event : met à jour la flamme quand l'état change. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : initialise la flamme. */
	virtual void BeginPlay() override;

private:
	/** Active ou coupe la flamme et sa lumière. */
	void UpdateFlameEffects();
};
