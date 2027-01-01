// Prototype : massif de roche creusable, en triangles. Chaque coup y creuse un trou dont la taille dépend de la puissance de l'outil.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Templates/SubclassOf.h"
#include "SFVeinVolume.generated.h"

class ASFDepositDebris;
class ASFMineralBase;
class UMaterialInterface;
class UProceduralMeshComponent;
class USoundAttenuation;
class USoundBase;
class UStaticMesh;

/** Un filon : il serpente dans la roche d'une cellule de départ à une cellule d'arrivée. */
USTRUCT(BlueprintType)
struct SPELLFORGE_API FSFVeinSeam
{
	GENERATED_BODY()

	/** Minerai donné par le filon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Seam")
	TSubclassOf<ASFMineralBase> MineralClass;

	/** Matériau des triangles du filon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Seam")
	TObjectPtr<UMaterialInterface> OreMaterial;

	/** Cellule de départ, près de la face ouverte. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Seam")
	FIntVector StartCell = FIntVector::ZeroValue;

	/** Cellule d'arrivée, en profondeur (souvent la chambre d'un cœur). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Seam")
	FIntVector EndCell = FIntVector::ZeroValue;

	/** Épaisseur du filon, en mètres. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Seam", meta = (ClampMin = "0.5"))
	float Radius = 1.2f;

	/** Amplitude des détours, en mètres. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Seam", meta = (ClampMin = "0"))
	float Wander = 2.f;

	/** Pureté loin du cœur, ou au départ du filon si le massif n'a pas de cœur de ce minerai (0 à 10). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Seam", meta = (ClampMin = "0", ClampMax = "10"))
	int32 PurityStart = 2;

	/** Pureté près du cœur, ou au bout du filon si le massif n'a pas de cœur de ce minerai (0 à 10). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Seam", meta = (ClampMin = "0", ClampMax = "10"))
	int32 PurityEnd = 9;
};

/** Une chambre déjà vide dans la roche, assez grande pour une foreuse. */
USTRUCT(BlueprintType)
struct SPELLFORGE_API FSFVeinChamber
{
	GENERATED_BODY()

	/** Première cellule vide (coin bas). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chamber")
	FIntVector MinCell = FIntVector::ZeroValue;

	/** Taille de la chambre, en mètres. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chamber")
	FIntVector Size = FIntVector(5, 5, 5);
};

UCLASS()
class SPELLFORGE_API ASFVeinVolume : public AActor
{
	GENERATED_BODY()

public:
	ASFVeinVolume();

	/** Taille du massif, en cellules. La face -X est ouverte, toutes les autres sont en roche incassable. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein")
	FIntVector GridSize = FIntVector(21, 24, 10);

	/** Taille d'une cellule (cm) : l'unité des filons et des chambres. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vein", meta = (ClampMin = "50"))
	float CellSize = 100.f;

	/** Taille des triangles de la roche (cm). Plus petit = plus détaillé, mais plus lourd. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vein", meta = (ClampMin = "20", ClampMax = "100"))
	float TriangleSize = 32.f;

	/** Relief de la paroi (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vein", meta = (ClampMin = "0", ClampMax = "80"))
	float Roughness = 35.f;

	/** Même graine, mêmes filons. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein")
	int32 Seed = 1;

	/** Filons cachés dans la roche. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein")
	TArray<FSFVeinSeam> Seams;

	/** Chambres vides dans la roche. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein")
	TArray<FSFVeinChamber> Chambers;

	/** Rayon du trou (cm) creusé par un outil de puissance 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein|Balance", meta = (ClampMin = "1"))
	float HoleRadiusAtPowerOne = 32.f;

	/** Effet de la puissance sur le rayon : rayon = rayon de base x puissance ^ exposant. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein|Balance", meta = (ClampMin = "0", ClampMax = "2"))
	float PowerExponent = 0.5f;

	/** Rayon maximal d'un coup d'outil (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein|Balance", meta = (ClampMin = "1"))
	float MaxHoleRadius = 250.f;

	/** Rayon minimal d'un coup d'outil (cm) : même un outil trop faible creuse toujours un peu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein|Balance", meta = (ClampMin = "1"))
	float MinHoleRadius = 20.f;

	/** Dureté de la roche : elle divise la puissance de l'outil, donc réduit la taille du trou. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein|Balance", meta = (ClampMin = "0.1"))
	float Hardness = 1.f;

	/** Dureté d'un filon par rapport à la roche (0.8 = 20 % plus tendre). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein|Balance", meta = (ClampMin = "0.1", ClampMax = "1"))
	float SeamHardness = 1.f;

	/** Minerais donnés par mètre cube de filon creusé. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein|Balance", meta = (ClampMin = "0"))
	float OrePerCubicMeter = 1.5f;

	/** Distance (cm) à laquelle un cœur n'enrichit plus les filons de son minerai. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein|Balance", meta = (ClampMin = "1"))
	float HeartRange = 1400.f;

	/** Variation aléatoire de la pureté. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein|Balance", meta = (ClampMin = "0"))
	int32 PurityJitter = 1;

	/** Multiplicateur de valeur du minerai à pureté 0. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein|Balance", meta = (ClampMin = "0"))
	float ValueAtPurityZero = 0.5f;

	/** Multiplicateur de valeur du minerai à pureté 10. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein|Balance", meta = (ClampMin = "0"))
	float ValueAtPurityMax = 2.f;

	/** Chance de géode brillante (0 à 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein|Balance", meta = (ClampMin = "0", ClampMax = "1"))
	float ShinyChance = 0.02f;

	/** Part des triangles d'un filon qui montrent du minerai à pureté 0 (0 à 1). Les autres ont l'air de roche. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vein|Look", meta = (ClampMin = "0", ClampMax = "1"))
	float OreShownAtPurityZero = 0.35f;

	/** Matériau de la roche. */
	UPROPERTY(EditAnywhere, Category = "Vein|Look")
	TObjectPtr<UMaterialInterface> RockMaterial;

	/** Matériau de la roche incassable. */
	UPROPERTY(EditAnywhere, Category = "Vein|Look")
	TObjectPtr<UMaterialInterface> BedrockMaterial;

	/** Classe des débris. */
	UPROPERTY(EditAnywhere, Category = "Vein|Look")
	TSubclassOf<ASFDepositDebris> DebrisClass;

	/** Meshes des débris. */
	UPROPERTY(EditAnywhere, Category = "Vein|Look")
	TArray<TObjectPtr<UStaticMesh>> DebrisMeshes;

	/** Débris pour un trou de 50 cm de rayon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Vein|Look", meta = (ClampMin = "0"))
	int32 DebrisPerHole = 4;

	/** Variantes du son de la roche qui casse, jamais deux fois la même de suite. */
	UPROPERTY(EditAnywhere, Category = "Vein|Audio")
	TArray<TObjectPtr<USoundBase>> BreakSounds;

	/** Son d'un minerai qui tombe. */
	UPROPERTY(EditAnywhere, Category = "Vein|Audio")
	TObjectPtr<USoundBase> OreSound;

	/** Atténuation des sons. */
	UPROPERTY(EditAnywhere, Category = "Vein|Audio")
	TObjectPtr<USoundAttenuation> Attenuation;

	/** Rayon du trou (cm) creusé par un outil de cette puissance, dans la roche ou dans un filon. */
	UFUNCTION(BlueprintPure, Category = "Vein")
	float GetHoleRadius(float Power, bool bInSeam = false) const;

	/** Dureté de la roche à cet endroit du massif. */
	UFUNCTION(BlueprintPure, Category = "Vein")
	virtual float GetRockHardness() const;

	/** Explosion : ce rayon (cm) vaut pour une roche de dureté 1. Renvoie le volume retiré (m3). */
	UFUNCTION(BlueprintCallable, Category = "Vein")
	float Blast(const FVector& Center, float Radius);

	/** Coup d'outil : creuse au point touché selon la puissance. Renvoie le volume retiré (m3). */
	UFUNCTION(BlueprintCallable, Category = "Vein")
	float MineAt(const FHitResult& Hit, float Power);

	/** Creuse un trou de ce rayon (cm) autour d'un point. Renvoie le volume retiré (m3). */
	UFUNCTION(BlueprintCallable, Category = "Vein")
	float Carve(const FVector& Center, float Radius, const FVector& PopDirection);

	/** Nombre de triangles affichés. */
	UFUNCTION(BlueprintPure, Category = "Vein")
	int32 GetTriangleCount() const;

	/** Minerais encore dans la roche (estimation). */
	UFUNCTION(BlueprintPure, Category = "Vein")
	int32 GetOreLeft() const;

	/** Pureté du filon à cet endroit du monde (0 à 10), ou -1 s'il n'y a pas de filon. */
	UFUNCTION(BlueprintPure, Category = "Vein")
	float GetPurityAt(const FVector& Location) const;

	/** Centre d'une cellule dans le monde. */
	UFUNCTION(BlueprintPure, Category = "Vein")
	FVector GetCellCenter(FIntVector Cell) const;

	/** Event : aperçu dans l'éditeur. */
	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	/** Event : génère la roche au début du jeu. */
	virtual void BeginPlay() override;

	/** Contenu d'un point. À partir de FirstSeam, c'est le numéro du filon. */
	static constexpr uint8 Rock = 0;
	static constexpr uint8 Bedrock = 1;
	static constexpr uint8 FirstSeam = 2;

	/** Points ajoutés autour du massif, pour que la surface dépasse sous les murs voisins. */
	static constexpr int32 Padding = 2;

	/** Taille d'un morceau de surface, en points. */
	static constexpr int32 ChunkSize = 16;

	/** Régénère tout : contenu de la roche puis surface. */
	void Rebuild();

	/** Matériau d'un contenu : roche, roche incassable ou filon. */
	virtual UMaterialInterface* GetContentMaterial(uint8 Content) const;

	/** Minerai donné par un filon. */
	virtual TSubclassOf<ASFMineralBase> GetSeamMineral(int32 SeamIndex) const;

	/** Remplit la roche : relief, bords incassables, filons, chambres. */
	virtual void Generate();

	/** Prépare une grille vide de cette taille (cm), dont le coin bas est à Corner dans le repère de l'acteur. */
	void Allocate(const FVector& Corner, const FVector& Size);

	/** Richesse (0 à 1) d'un point selon le cœur le plus proche. */
	float GetRichness(const FVector& Local, const TArray<FVector>& Hearts) const;

	/** Point de la grille le plus proche, peut-être hors du massif. */
	FIntVector ToSample(const FVector& Local) const;

	/** Trace un filon dans la roche. */
	void TraceSeam(int32 SeamIndex, FRandomStream& Random);

	/** Crée les morceaux de surface. */
	void CreateChunks();

	/** Recalcule les triangles d'un morceau. */
	void BuildChunk(int32 ChunkIndex);

	/** Sommet de la surface dans une maille. Faux si la surface n'y passe pas. */
	bool FindSurfacePoint(const FIntVector& Cell, FVector& Out) const;

	/** Numéro du point le plus proche, ou INDEX_NONE hors du massif. */
	int32 GetNearestIndex(const FVector& Local) const;

	/** Supprime les morceaux de roche qui flottent dans cette zone. */
	void RemoveFloatingRock(const FIntVector& Min, const FIntVector& Max);

	bool IsSample(const FIntVector& Sample) const;
	int32 ToIndex(const FIntVector& Sample) const;

	/** Position d'un point, dans le repère de l'acteur. */
	FVector ToLocal(const FIntVector& Sample) const;

	/** Fait tomber un minerai du filon. */
	void SpawnOre(const FVector& Location, int32 SeamIndex, float BasePurity, const FVector& PopDirection);

	/** Éclats de roche physiques. */
	void SpawnDebris(const FVector& Center, const FVector& PopDirection, int32 Count, float Spread);

	/** Réveille les objets posés sur la roche disparue. */
	void WakeItemsAround(const FVector& Center, float Radius) const;

	/** Coin bas de la grille, dans le repère de l'acteur. */
	FVector GridCorner = FVector::ZeroVector;

	/** Distance (cm) au cœur où la pureté est déjà maximale : sa chambre est vide. */
	float HeartCoreRadius = 250.f;

	/** Nombre de points sur chaque axe. */
	FIntVector Samples = FIntVector::ZeroValue;

	/** Nombre de morceaux sur chaque axe. */
	FIntVector ChunkCount = FIntVector::ZeroValue;

	/** Distance à la surface en chaque point (cm) : positif dans la roche, négatif dans le vide. */
	TArray<float> Density;

	/** Densité minimale de chaque point : la roche incassable. */
	TArray<float> Solid;

	/** Contenu de chaque point. */
	TArray<uint8> Contents;

	/** Pureté du filon en chaque point (0 à 10). */
	TArray<float> SeamPurity;

	/** Volume de filon creusé qui n'a pas encore donné de minerai (m3), par filon. */
	TArray<float> PendingOre;

	/** Morceaux de surface. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UProceduralMeshComponent>> Chunks;

	/** Dernière variante de roche cassée jouée. */
	int32 LastBreakSound = INDEX_NONE;
};
