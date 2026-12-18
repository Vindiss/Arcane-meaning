// Lingot (ancienne logique de BP_IngotBase).
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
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

	/** Pureté héritée du minerai fondu (0 à 10). 5 laisse la valeur et la taille d'origine. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Ingot|Purity")
	int32 Purity = 5;

	/** Multiplicateur de valeur à pureté 0. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ingot|Purity", meta = (ClampMin = "0"))
	float ValueAtPurityZero = 0.4f;

	/** Multiplicateur de valeur à pureté 10. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ingot|Purity", meta = (ClampMin = "0"))
	float ValueAtPurityMax = 1.6f;

	/** Multiplicateur de taille à pureté 0. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ingot|Purity", meta = (ClampMin = "0.1"))
	float SizeAtPurityZero = 0.7f;

	/** Multiplicateur de taille à pureté 10. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ingot|Purity", meta = (ClampMin = "0.1"))
	float SizeAtPurityMax = 1.3f;

	/** Ligne de DT_Ingots qui règle valeur, pureté, taille et refroidissement. Vide : les valeurs du Blueprint s'appliquent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ingot|Data", meta = (RowType = "/Script/Spellforge.SFIngotData"))
	FDataTableRowHandle IngotData;

	/** Secondes pour perdre un degré de chaleur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Ingot", meta = (ClampMin = "0.01"))
	float SecondsPerHeatDegree = 2.f;

	/** Recopie la ligne de données choisie dans les propriétés du lingot. */
	void ApplyIngotData();

	/** Event : les données du lingot sont appliquées à la construction. */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Donne au lingot la pureté du minerai : ajuste sa valeur et sa taille. */
	UFUNCTION(BlueprintCallable, Category = "Ingot")
	void SetPurity(int32 NewPurity);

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

	/** Valeur de base issue de DT_Ingots (négatif : on part de celle de la classe). */
	float BaseValue = -1.f;

	/** Facteur de taille déjà appliqué par la pureté. */
	float AppliedSize = 1.f;
};
