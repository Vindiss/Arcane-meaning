// Bâton de dynamite consommable : allumé au clic droit, il explose et détruit les rochers.
#pragma once

#include "CoreMinimal.h"
#include "SFToolBase.h"
#include "SFDynamite.generated.h"

class UAudioComponent;
class UNiagaraSystem;
class USoundBase;

UCLASS()
class SPELLFORGE_API ASFDynamite : public ASFToolBase
{
	GENERATED_BODY()

public:
	/** Durée de la mèche (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dynamite", meta = (ClampMin = "0.1"))
	float FuseTime = 7.f;

	/** Rayon de destruction autour du bâton. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dynamite", meta = (ClampMin = "1"))
	float BlastRadius = 350.f;

	/** Rayon du trou creusé dans une roche de dureté 1 (cm) : une roche plus dure donne un trou plus petit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dynamite", meta = (ClampMin = "0"))
	float VeinBlastRadius = 230.f;

	/** Bout de la mèche, dans le repère du mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dynamite|VFX")
	FVector FuseTip = FVector::ZeroVector;

	/** Flamme au bout de la mèche. */
	UPROPERTY(EditAnywhere, Category = "Dynamite|VFX")
	TObjectPtr<UNiagaraSystem> FuseEffect;

	/** Taille de la flamme. */
	UPROPERTY(EditAnywhere, Category = "Dynamite|VFX")
	float FuseEffectScale = 0.6f;

	/** Poussière de l'explosion et de chaque rocher détruit. */
	UPROPERTY(EditAnywhere, Category = "Dynamite|VFX")
	TObjectPtr<UNiagaraSystem> BlastDust;

	/** Éclats de l'explosion et de chaque rocher détruit. */
	UPROPERTY(EditAnywhere, Category = "Dynamite|VFX")
	TObjectPtr<UNiagaraSystem> BlastChips;

	/** Grésillement répété tant que la mèche brûle. */
	UPROPERTY(EditAnywhere, Category = "Dynamite|Audio")
	TObjectPtr<USoundBase> FuseSound;

	/** Son de l'explosion. */
	UPROPERTY(EditAnywhere, Category = "Dynamite|Audio")
	TObjectPtr<USoundBase> ExplosionSound;

	/** Vrai dès que la mèche est allumée. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Dynamite")
	bool bLit = false;

	/** Allume la mèche (sans effet si elle brûle déjà). */
	UFUNCTION(BlueprintCallable, Category = "Dynamite")
	void LightFuse();

	/** Event : la flamme suit le rendu du bâton (en main ou dans le monde). */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Le clic gauche ne fait rien. */
	virtual void PrimaryUse() override {}

	/** Clic droit : allume la mèche. */
	virtual void SecondaryUse() override;

private:
	/** Détruit les rochers alentour puis le bâton. */
	void Explode();

	/** Retire le bâton des mains du joueur avant sa destruction. */
	void LeavePlayerHands();

	/** Un tic de la mèche. */
	void Sizzle();

	/** Poussière, éclats et éclair de lumière. */
	void SpawnBlastEffects(const FVector& Location) const;

	/** Flamme allumée au bout de la mèche. */
	UPROPERTY(Transient)
	TObjectPtr<class UNiagaraComponent> Flame;

	FTimerHandle FuseHandle;
	FTimerHandle SizzleHandle;
};
