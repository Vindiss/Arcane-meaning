// Refroidisseur de lingots (ancienne logique de BP_MagicCooler).
#pragma once

#include "CoreMinimal.h"
#include "SFBuildBase.h"
#include "Engine/HitResult.h"
#include "SFMagicCooler.generated.h"

class AActor;
class UMaterialInstanceDynamic;
class UPrimitiveComponent;

class ASFIngotBase;
class UNiagaraSystem;

UCLASS()
class SPELLFORGE_API ASFMagicCooler : public ASFBuildBase
{
	GENERATED_BODY()

public:
	/** Chaleur retirée par seconde. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cooler")
	float CoolingPower = 0.f;

	/** Éclaboussure à l'entrée dans l'eau. */
	UPROPERTY(EditAnywhere, Category = "Cooler|FX")
	TObjectPtr<UNiagaraSystem> SplashFX;

	/** Vapeur au refroidissement. */
	UPROPERTY(EditAnywhere, Category = "Cooler|FX")
	TObjectPtr<UNiagaraSystem> SteamFX;

	/** Event : runes et refroidissement des lingots présents. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : crée les matériaux dynamiques et branche la zone de refroidissement. */
	virtual void BeginPlay() override;

private:
	/** Ajoute une onde sur l'eau à la position de la cible. */
	void AddRipple(const AActor* Target, float Strength);

	/** Onde dont la force dépend de la vitesse de l'objet. */
	void SplashFrom(const AActor* Other);

	/** Vapeur au-dessus du lingot. */
	void Quench(const AActor* Ingot);

	/** Allume ou éteint les runes. */
	void UpdateRunes();

	/** Event : un objet entre dans l'eau. */
	UFUNCTION()
	void OnWaterBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Matériau dynamique de l'eau. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> WaterMID;

	/** Matériau dynamique des runes. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RuneMID;

	/** Prochaine onde à utiliser (0 à 3). */
	int32 RippleIndex = 0;

	/** Vrai si les runes sont allumées. */
	bool bRunesLit = false;
};
