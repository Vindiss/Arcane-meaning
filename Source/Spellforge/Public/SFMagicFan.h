// Ventilateur magique (ancienne logique de BP_MagicFan).
#pragma once

#include "CoreMinimal.h"
#include "SFBuildBase.h"
#include "SFMagicFan.generated.h"

class UAudioComponent;
class USoundAttenuation;
class USoundBase;

UCLASS()
class SPELLFORGE_API ASFMagicFan : public ASFBuildBase
{
	GENERATED_BODY()

public:
	/** Force de poussée. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fan")
	float PushStrength = 0.f;

	/** Atténuation de la poussée (non utilisée par le Blueprint d'origine). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fan")
	float WindForceFalloff = 0.f;

	/** Son d'allumage. */
	UPROPERTY(EditAnywhere, Category = "Fan|Audio")
	TObjectPtr<USoundBase> PowerOnSound;

	/** Son d'extinction. */
	UPROPERTY(EditAnywhere, Category = "Fan|Audio")
	TObjectPtr<USoundBase> PowerOffSound;

	/** Boucle du ventilateur. */
	UPROPERTY(EditAnywhere, Category = "Fan|Audio")
	TObjectPtr<USoundBase> LoopSound;

	/** Atténuation des sons de la machine. */
	UPROPERTY(EditAnywhere, Category = "Fan|Audio")
	TObjectPtr<USoundAttenuation> MachineAttenuation;

	/** Event : sons et poussée des objets dans le souffle. */
	virtual void Tick(float DeltaSeconds) override;

	/** Event : clic gauche quand le ventilateur est équipé, allume ou éteint. */
	virtual void UseToolPrimary() override;

protected:
	/** Event : le ventilateur est équipable. */
	virtual void BeginPlay() override;

private:
	/** Joue les sons quand l'état change. */
	void UpdateRunAudio();

	/** Allume ou coupe l'effet de vent (composant « WindVFX ») selon l'état du ventilateur. */
	void UpdateWindEffects();

	/** Boucle sonore en cours. */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> RunAudio;

	/** État allumé à la frame précédente. */
	bool bPrevActive = false;
};
