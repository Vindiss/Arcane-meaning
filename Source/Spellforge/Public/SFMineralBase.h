// Minerai (ancienne logique de BP_Mineral_Base).
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "SFItemBase.h"
#include "Templates/SubclassOf.h"
#include "SFMineralBase.generated.h"

class AActor;
class AController;
class UMaterialInstanceDynamic;

class UDamageType;

UCLASS()
class SPELLFORGE_API ASFMineralBase : public ASFItemBase
{
	GENERATED_BODY()

public:
	/** Valeur de vente. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mineral")
	float Value = 0.f;

	/** Points de vie (minerais cassables). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mineral")
	float HP = 0.f;

	/** Vrai si le feu magique peut le fondre. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mineral")
	bool bMeltable = false;

	/** Poids. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mineral")
	float Weight = 0.f;

	/** Friction. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mineral")
	float Friction = 0.f;

	/** Temps avant disparition (0 ou moins : jamais). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mineral")
	float SurvivalTime = 0.f;

	/** Vrai si le minerai disparaît après SurvivalTime. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Mineral")
	bool bHasSurvival = false;

	/** Vrai si les dégâts peuvent le casser. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mineral")
	bool bBreakable = false;

	/** Classe de ce minerai. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Mineral")
	TSubclassOf<ASFMineralBase> CurrentMineral;

	/** Chaleur de fusion accumulée. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mineral")
	float MeltingValue = 0.f;

	/** Chaleur nécessaire pour fondre. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mineral")
	float MeltingPoint = 0.f;

	/** Derniers dégâts reçus. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Mineral")
	float Damage = 0.f;

	/** Classe de l'acteur créé par la fusion (lingot). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mineral")
	TSubclassOf<AActor> MeltedIngot;

	/** Vrai si le minerai est brillant (valeur doublée). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mineral")
	bool bShiny = false;

	/** Type de minerai. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mineral")
	FName OreType;

	/** Vrai si friable. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mineral")
	bool bFriable = false;

	/** Pureté de 0 à 10. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mineral")
	int32 Purity = 0;

	/** Ligne de DT_Minerals qui règle valeur, poids, durabilité et fusion. Vide : les valeurs du Blueprint s'appliquent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mineral|Data", meta = (RowType = "/Script/Spellforge.SFMineralData"))
	FDataTableRowHandle MineralData;

	/** Recopie la ligne de données choisie dans les propriétés du minerai. */
	void ApplyMineralData();

	/** Règle les valeurs données à l'apparition (avant FinishSpawning). */
	void InitSpawn(float InValue, float InHP, bool bInMeltable, float InWeight, float InFriction, float InSurvival,
		bool bInShiny, int32 InPurity);

	/** Renvoie la valeur de vente (doublée si brillant). */
	UFUNCTION(BlueprintPure, Category = "Mineral")
	float GetSellValue() const;

	/** Change la pureté (0 à 10) et met à jour l'apparence. */
	UFUNCTION(BlueprintCallable, Category = "Mineral")
	void SetPurity(int32 NewPurity);

	/** Applique pureté et brillance aux matériaux. */
	UFUNCTION(BlueprintCallable, Category = "Mineral")
	void UpdateGeodeVisuals();

	/** Event : apparence mise à jour à la construction. */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Event : disparition après le temps de survie. */
	virtual void Tick(float DeltaSeconds) override;

	/** Event : dégâts reçus (fusion ou casse). */
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator,
		AActor* DamageCauser) override;

protected:
	/** Event : initialise le minerai. */
	virtual void BeginPlay() override;

private:
	/** Active le compte à rebours si SurvivalTime est positif. */
	void Setup();

	/** Matériau dynamique de la coque. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ShellMID;

	/** Matériau dynamique du cœur. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> CoreMID;
};
