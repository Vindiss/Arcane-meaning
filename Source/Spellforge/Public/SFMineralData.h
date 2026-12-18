// Lignes des tables de données des minerais et des lingots.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "SFMineralData.generated.h"

/** Paramètres d'un type de minerai : une ligne par minerai dans DT_Minerals. */
USTRUCT(BlueprintType)
struct SPELLFORGE_API FSFMineralData : public FTableRowBase
{
	GENERATED_BODY()

	/** Valeur de vente d'un minerai de pureté normale. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sale")
	float Value = 15.f;

	/** Poids. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
	float Weight = 10.f;

	/** Friction. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Physics")
	float Friction = 1.f;

	/** Vrai si les dégâts peuvent le casser. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Durability")
	bool bBreakable = true;

	/** Points de vie quand il est cassable. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Durability", meta = (EditCondition = "bBreakable"))
	float HP = 1.f;

	/** Vrai si friable. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Durability")
	bool bFriable = false;

	/** Temps avant disparition en secondes (0 ou moins : jamais). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Durability")
	float SurvivalTime = -1.f;

	/** Vrai si le feu magique peut le fondre en lingot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Smelting")
	bool bMeltable = false;

	/** Chaleur à encaisser avant de fondre (c'est aussi la chaleur de départ du lingot). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Smelting", meta = (EditCondition = "bMeltable"))
	float MeltingPoint = 30.f;
};

/** Paramètres d'un type de lingot : une ligne par lingot dans DT_Ingots. */
USTRUCT(BlueprintType)
struct SPELLFORGE_API FSFIngotData : public FTableRowBase
{
	GENERATED_BODY()

	/** Valeur de vente une fois refroidi, à pureté 5. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sale")
	float Value = 30.f;

	/** Multiplicateur de valeur à pureté 0. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Purity", meta = (ClampMin = "0"))
	float ValueAtPurityZero = 0.4f;

	/** Multiplicateur de valeur à pureté 10. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Purity", meta = (ClampMin = "0"))
	float ValueAtPurityMax = 1.6f;

	/** Multiplicateur de taille à pureté 0. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Purity", meta = (ClampMin = "0.1"))
	float SizeAtPurityZero = 0.7f;

	/** Multiplicateur de taille à pureté 10. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Purity", meta = (ClampMin = "0.1"))
	float SizeAtPurityMax = 1.3f;

	/** Taille du mesh du lingot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Look", meta = (ClampMin = "0.1"))
	float MeshScale = 1.5f;

	/** Secondes pour perdre un degré de chaleur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cooling", meta = (ClampMin = "0.01"))
	float SecondsPerHeatDegree = 2.f;
};

class ASFMineralBase;
class UStaticMesh;
class USoundAttenuation;
class USoundBase;

/** Paramètres d'un type de gisement : une ligne par gisement dans DT_Deposits. */
USTRUCT(BlueprintType)
struct SPELLFORGE_API FSFDepositData : public FTableRowBase
{
	GENERATED_BODY()

	/** Minerai donné par le gisement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yield")
	TSubclassOf<ASFMineralBase> MineralClass;

	/** Points de vie totaux. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yield", meta = (ClampMin = "1"))
	float TotalHP = 100.f;

	/** Une géode tombe tous les X points de vie perdus. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yield", meta = (ClampMin = "0.1"))
	float GeodeEveryHP = 10.f;

	/** Secondes avant réapparition une fois épuisé. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yield")
	float RespawnDelay = 30.f;

	/** Vitesse d'éjection des géodes par la foreuse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Yield")
	float EjectSpeed = 350.f;

	/** Pourcentage de PV restants sous lequel la couche extérieure disparaît. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layers")
	float OuterLayerMinPercent = 80.f;

	/** Pourcentage de PV restants sous lequel la couche intermédiaire disparaît. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Layers")
	float IntermediateLayerMinPercent = 40.f;

	/** Pureté des géodes de la couche extérieure (0 à 10). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Purity", meta = (ClampMin = "0", ClampMax = "10"))
	int32 PurityOuter = 2;

	/** Pureté des géodes de la couche intermédiaire (0 à 10). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Purity", meta = (ClampMin = "0", ClampMax = "10"))
	int32 PurityIntermediate = 5;

	/** Pureté des géodes du noyau (0 à 10). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Purity", meta = (ClampMin = "0", ClampMax = "10"))
	int32 PurityCore = 8;

	/** Variation aléatoire de la pureté. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Purity", meta = (ClampMin = "0"))
	int32 PurityJitter = 1;

	/** Chance de géode brillante à la pioche (0 à 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shiny", meta = (ClampMin = "0", ClampMax = "1"))
	float PickaxeShinyChance = 0.02f;

	/** Chance de géode brillante à la foreuse (0 à 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shiny", meta = (ClampMin = "0", ClampMax = "1"))
	float DrillShinyChance = 0.05f;

	/** Nombre de débris au changement de couche. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debris", meta = (ClampMin = "0"))
	int32 DebrisCount = 12;

	/** Mesh de la couche extérieure. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshOuter;

	/** Mesh de la couche intermédiaire. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshIntermediate;

	/** Mesh du noyau. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TObjectPtr<UStaticMesh> MeshCore;

	/** Meshes des débris. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Meshes")
	TArray<TObjectPtr<UStaticMesh>> DebrisMeshes;
};
