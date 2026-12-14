// Gisement (ancienne logique de BP_GisementBase).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Templates/SubclassOf.h"
#include "SFGisementBase.generated.h"

class AActor;
class AController;

class ASFMineralBase;

UCLASS()
class SPELLFORGE_API ASFGisementBase : public AActor
{
	GENERATED_BODY()

public:
	/** Points de vie restants. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Deposit")
	float CurrentHP = 0.f;

	/** Points de vie maximum. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	float MaxHP = 0.f;

	/** Durée de régénération (non utilisée par le Blueprint d'origine, qui attend 5 s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	float RefreshTime = 0.f;

	/** Vrai quand le gisement est épuisé. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Deposit")
	bool bEmpty = false;

	/** Minerai donné par ce gisement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	TSubclassOf<ASFMineralBase> CurrentMineral;

	/** Dégâts nécessaires pour obtenir un minerai. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	float DamagePerMineral = 0.f;

	/** Dégâts cumulés vers le prochain minerai. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Deposit")
	float DamageProgress = 0.f;

	/** Event : dégâts reçus, fait tomber les minerais. */
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator,
		AActor* DamageCauser) override;

protected:
	/** Event : remplit le gisement. */
	virtual void BeginPlay() override;

private:
	/** Fait apparaître un minerai (minage à la main). */
	void SpawnHandMineral();

	/** Event : le gisement se régénère. */
	void RefillDeposit();
};
