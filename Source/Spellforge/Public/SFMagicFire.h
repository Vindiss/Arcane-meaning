// Feu magique de fusion (ancienne logique de BP_MagicFire).
#pragma once

#include "CoreMinimal.h"
#include "SFBuildBase.h"
#include "SFMagicFire.generated.h"

class USFPowerAudioComponent;

UCLASS()
class SPELLFORGE_API ASFMagicFire : public ASFBuildBase
{
	GENERATED_BODY()

public:
	ASFMagicFire();

	/** Chaleur appliquée aux minerais fondables. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire")
	float SmeltPower = 0.f;

	/** Event : met à jour les effets et fond les minerais à l'allumage. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : initialise les effets. */
	virtual void BeginPlay() override;

private:
	/** Sons d'allumage, d'extinction et de combustion. */
	UPROPERTY(VisibleAnywhere, Category = "Audio")
	TObjectPtr<USFPowerAudioComponent> PowerAudio;

	/** Ajuste l'aura aux limites de la zone de fusion. */
	void FitAura();

	/** Active ou coupe la flamme et sa lumière. */
	void UpdateFireEffects();
};
