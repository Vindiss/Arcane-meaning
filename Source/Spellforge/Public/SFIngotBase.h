// Lingot (ancienne logique de BP_IngotBase).
#pragma once

#include "CoreMinimal.h"
#include "SFItemBase.h"
#include "SFIngotBase.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;

UCLASS()
class SPELLFORGE_API ASFIngotBase : public ASFItemBase
{
	GENERATED_BODY()

public:
	/** Vrai tant que le lingot est chaud. */
	UPROPERTY(Transient, BlueprintReadWrite, Category = "Ingot")
	bool bHot = false;

	/** Valeur une fois refroidi. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Ingot")
	float NewValue = 0.f;

	/** Chaleur actuelle. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ingot")
	float CurrentHeat = 0.f;

	/** Valeur finale. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ingot")
	float FinalVal = 0.f;

	/** Temps écoulé depuis le dernier degré perdu. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Ingot")
	float CoolTime = 0.f;

	/** Matériau de lueur posé par-dessus le lingot. */
	UPROPERTY(EditAnywhere, Category = "Ingot")
	TObjectPtr<UMaterialInterface> HeatMaterial;

	/** Mémorise la chaleur de départ pour la lueur. */
	UFUNCTION(BlueprintCallable, Category = "Ingot")
	void CaptureSmeltingHeat();

	/** Event : refroidissement et lueur. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : le lingot apparaît chaud. */
	virtual void BeginPlay() override;

private:
	/** Crée la lueur de chaleur. */
	void InitializeHeatOverlay();

	/** Fait évoluer la lueur vers la chaleur actuelle. */
	void UpdateHeatOverlay(float DeltaTime);

	/** Matériau dynamique de la lueur. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HeatOverlay;

	/** Chaleur au moment de la fusion. */
	float StartingVisualHeat = 0.f;

	/** Intensité de lueur affichée (0 à 1). */
	float DisplayedHeat = 0.f;
};
