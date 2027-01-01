// Gisement à couches (ancienne logique de BP_Deposit_V2).
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "Templates/SubclassOf.h"
#include "SFDepositV2.generated.h"

class AActor;
class AController;
class USoundAttenuation;
class USoundBase;
class UStaticMesh;

class ASFDepositDebris;
class ASFMineralBase;

UCLASS()
class SPELLFORGE_API ASFDepositV2 : public AActor
{
	GENERATED_BODY()

public:
	/** Points de vie totaux. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	float TotalHP = 0.f;

	/** Une géode tombe tous les X points de vie perdus. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	float GeodeEveryHP = 0.f;

	/** Vrai : cœur de filon, ne s'épuise jamais et donne toujours la pureté du noyau. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	bool bEndless = false;

	/** Cœur de filon : multiplicateur de valeur du minerai à pureté 0. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit", meta = (ClampMin = "0", EditCondition = "bEndless"))
	float HeartValueAtPurityZero = 0.5f;

	/** Cœur de filon : multiplicateur de valeur du minerai à pureté 10. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit", meta = (ClampMin = "0", EditCondition = "bEndless"))
	float HeartValueAtPurityMax = 2.f;

	/** Temps avant réapparition. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	float RespawnDelay = 0.f;

	/** Pourcentage minimal de la couche extérieure. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	float OuterLayerMinPercent = 0.f;

	/** Pourcentage minimal de la couche intermédiaire. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	float IntermediateLayerMinPercent = 0.f;

	/** Pureté de la couche extérieure. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	int32 PurityOuter = 0;

	/** Pureté de la couche intermédiaire. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	int32 PurityIntermediate = 0;

	/** Pureté du noyau. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	int32 PurityCore = 0;

	/** Variation aléatoire de la pureté. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	int32 PurityJitter = 0;

	/** Chance de géode brillante à la pioche. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	float PickaxeShinyChance = 0.f;

	/** Chance de géode brillante à la foreuse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	float DrillShinyChance = 0.f;

	/** Nombre de débris au changement de couche. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	int32 DebrisCount = 0;

	/** Mesh de la couche extérieure. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	TObjectPtr<UStaticMesh> MeshOuter;

	/** Mesh de la couche intermédiaire. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	TObjectPtr<UStaticMesh> MeshIntermediate;

	/** Mesh du noyau. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	TObjectPtr<UStaticMesh> MeshCore;

	/** Meshes des débris. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	TArray<TObjectPtr<UStaticMesh>> DebrisMeshes;

	/** Vitesse d'éjection des géodes par la foreuse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	float EjectSpeed = 0.f;

	/** Minerai donné par ce gisement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit")
	TSubclassOf<ASFMineralBase> MineralClass;

	/** Classe des débris. */
	UPROPERTY(EditAnywhere, Category = "Deposit")
	TSubclassOf<ASFDepositDebris> DebrisClass;

	/** Son d'apparition d'une géode éjectée. */
	UPROPERTY(EditAnywhere, Category = "Deposit|Audio")
	TObjectPtr<USoundBase> PopSound;

	/** Atténuation du son. */
	UPROPERTY(EditAnywhere, Category = "Deposit|Audio")
	TObjectPtr<USoundAttenuation> PopAttenuation;

	/** Ligne de DT_Deposits qui règle rendement, couches, pureté, brillance et meshes. Vide : les valeurs du Blueprint s'appliquent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deposit|Data", meta = (RowType = "/Script/Spellforge.SFDepositData"))
	FDataTableRowHandle DepositData;

	/** Recopie la ligne de données choisie dans les propriétés du gisement. */
	void ApplyDepositData();

	/** Event : données appliquées et couche extérieure affichée à la construction. */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Event : dégâts reçus de la pioche ou de la foreuse. */
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator,
		AActor* DamageCauser) override;

protected:
	/** Variantes du son d'un coup sur le gisement ou le cœur, jamais deux fois la même de suite. La foreuse a déjà ses propres sons. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit|Audio")
	TArray<TObjectPtr<USoundBase>> HitSounds;

	/** Atténuation de ces sons. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Deposit|Audio")
	TObjectPtr<USoundAttenuation> HitAttenuation;

	/** Event : remet les points de vie au total. */
	virtual void BeginPlay() override;

private:
	/** Dernière variante de coup jouée. */
	int32 LastHitSound = INDEX_NONE;

	/** Retire les PV, fait tomber les géodes et met à jour la couche. */
	void ProcessDamage(float Damage);

	/** Fait tomber une géode. */
	void SpawnGeode();

	/** Crée un débris physique. */
	void SpawnOneDebris(const FVector& Location, int32 MeshIndex, const FVector& Impulse, float Life);

	/** Gerbe de débris au changement de couche. */
	void SpawnDebris(int32 NewStage);

	/** Fragments au sol pendant la réapparition. */
	void SpawnPebbles();

	/** Crée un fragment fixe. */
	void SpawnOnePebble(const FVector& Location, int32 MeshIndex, float Life);

	/** Change le mesh quand la couche change. */
	void OnStageChanged(int32 NewStage);

	/** Calcule la couche selon le pourcentage de PV. */
	void UpdateStage();

	/** Épuise le gisement. */
	void Deplete();

	/** Event : le gisement réapparaît. */
	void Respawn();

	/** Points de vie restants. */
	float CurrentHP = 0.f;

	/** PV perdus vers la prochaine géode. */
	float HPAccum = 0.f;

	/** Couche : 0 extérieure, 1 intermédiaire, 2 noyau. */
	int32 Stage = 0;

	/** Vrai quand le gisement est épuisé. */
	bool bDepleted = false;

	/** Chance de brillant du dernier coup. */
	float CurrentShinyChance = 0.f;

	/** Point d'apparition de la prochaine géode. */
	FTransform SpawnXform;

	/** Vrai si le dernier coup vient de la foreuse. */
	bool bFromDrill = false;

	/** Direction d'éjection. */
	FVector EjectDir = FVector::ZeroVector;
};
