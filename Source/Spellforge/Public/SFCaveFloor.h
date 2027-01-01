// Prototype : un étage de grotte creusable. La salle centrale est faite à la main ; la roche, les cœurs et les filons sont générés à partir de ses murs.
#pragma once

#include "CoreMinimal.h"
#include "SFVeinVolume.h"
#include "SFCaveFloor.generated.h"

class ASFDepositV2;

/** Ce qui change d'un étage à l'autre : le minerai et les couleurs. Un élément vide garde le réglage général. */
USTRUCT(BlueprintType)
struct SPELLFORGE_API FSFCaveTheme
{
	GENERATED_BODY()

	/** Seul minerai de l'étage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme")
	TSubclassOf<ASFMineralBase> MineralClass;

	/** Cœur de ce minerai. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme")
	TSubclassOf<ASFDepositV2> HeartClass;

	/** Matériau des filons. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme")
	TObjectPtr<UMaterialInterface> OreMaterial;

	/** Matériau de la roche. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme")
	TObjectPtr<UMaterialInterface> RockMaterial;

	/** Matériau de la roche incassable. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Theme")
	TObjectPtr<UMaterialInterface> BedrockMaterial;
};

/**
 * L'acteur se place au centre de la salle, au niveau du sol. Tout dépend du numéro d'étage et de la graine.
 * Un seul minerai par étage, donné par son thème. Le premier élément de « Seams » règle la pureté (le reste y est ignoré).
 */
UCLASS()
class SPELLFORGE_API ASFCaveFloor : public ASFVeinVolume
{
	GENERATED_BODY()

public:
	ASFCaveFloor();

	/** Numéro de l'étage : plus il est profond, plus il est grand et riche en cœurs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave", meta = (ClampMin = "1", ClampMax = "8"))
	int32 FloorNumber = 1;

	/** Thème de chaque étage, dans l'ordre. Les étages suivants gardent le dernier. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave")
	TArray<FSFCaveTheme> Themes;

	/** Dureté multipliée à chaque étage (1.5 = +50 %). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave", meta = (ClampMin = "1", ClampMax = "3"))
	float HardnessPerFloor = 1.5f;

	/** Le puits de l'ascenseur descend vers l'étage suivant. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Elevator")
	bool bElevatorDown = false;

	/** Le puits de l'ascenseur arrive de l'étage du dessus. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Elevator")
	bool bElevatorUp = false;

	/** Direction du puits de l'ascenseur vu du centre de la salle (degrés). La même pour tous les étages. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Elevator")
	float ElevatorAngle = 0.f;

	/** Demi-largeur du puits de l'ascenseur (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Elevator", meta = (ClampMin = "120", ClampMax = "300"))
	float ElevatorHalfSize = 165.f;

	/** Hauteur du puits au-dessus du sol, à l'étage où l'ascenseur s'arrête de monter : la place de la poulie (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Elevator", meta = (ClampMin = "350"))
	float ElevatorHeadroom = 620.f;

	/** Rayon moyen de l'étage 1 (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Size", meta = (ClampMin = "1800", ClampMax = "4000"))
	float FirstRadius = 3000.f;

	/** Rayon gagné à chaque étage (0.15 = +15 %). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Size", meta = (ClampMin = "0", ClampMax = "0.3"))
	float RadiusGrowth = 0.15f;

	/** Hauteur de roche de l'étage 1 (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Size", meta = (ClampMin = "1000", ClampMax = "3000"))
	float FirstHeight = 1600.f;

	/** Hauteur gagnée à chaque étage (0.1 = +10 %). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Size", meta = (ClampMin = "0", ClampMax = "0.3"))
	float HeightGrowth = 0.1f;

	/** Rayon de la salle centrale, faite à la main (cm). La roche commence ici ; le même rayon pour tous les étages. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Room", meta = (ClampMin = "600"))
	float RoomRadius = 1200.f;

	/** Le mur recule au hasard jusqu'à cette distance derrière le bord de la salle (cm). Il n'avance jamais dedans. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Room", meta = (ClampMin = "0", ClampMax = "300"))
	float WallVariation = 120.f;

	/** Hauteur du plafond de la salle au milieu (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Room", meta = (ClampMin = "400"))
	float RoomHeight = 900.f;

	/** Hauteur du plafond de la salle au ras des murs (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Room", meta = (ClampMin = "350"))
	float RimHeight = 620.f;

	/** Rayon du puits de lumière au centre (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Room", meta = (ClampMin = "150"))
	float LightShaftRadius = 400.f;

	/** Vrai : le puits de lumière continue sous la salle vers l'étage suivant. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Room")
	bool bHoleInFloor = false;

	/** Nombre de cœurs à l'étage 1. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Hearts", meta = (ClampMin = "1", ClampMax = "12"))
	int32 FirstHearts = 4;

	/** Cœurs ajoutés à chaque étage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Hearts", meta = (ClampMin = "0", ClampMax = "4"))
	int32 HeartsPerFloor = 1;

	/** Distance minimale entre un cœur et le centre, à l'étage 1 (cm). Elle grandit avec le rayon. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Hearts", meta = (ClampMin = "0"))
	float HeartMinDistance = 1400.f;

	/** Rayon de la cavité d'un cœur (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Hearts", meta = (ClampMin = "150", ClampMax = "600"))
	float CavityRadius = 350.f;

	/** Roche creusable minimale entre une cavité et la roche incassable (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Hearts", meta = (ClampMin = "0"))
	float BedrockGap = 150.f;

	/** Cœur placé dans chaque cavité au début du jeu, si le thème n'en donne pas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Hearts")
	TSubclassOf<ASFDepositV2> HeartClass;

	/** Hauteur du milieu du cœur au-dessus de son origine (cm), pour qu'il flotte au centre de la cavité. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Hearts")
	float HeartCenterHeight = 0.f;

	/** Filons qui débouchent toujours dans la salle centrale, à l'étage 1. Un de plus tous les deux étages. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Veins", meta = (ClampMin = "1", ClampMax = "12"))
	int32 FirstLinkedVeins = 2;

	/** Branches au hasard partant de chaque cœur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Veins", meta = (ClampMin = "0", ClampMax = "6"))
	int32 BranchesPerHeart = 2;

	/** Rayon des filons principaux (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Veins", meta = (ClampMin = "40", ClampMax = "250"))
	float VeinRadius = 95.f;

	/** Pureté gagnée là où deux filons se croisent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave|Veins", meta = (ClampMin = "0", ClampMax = "10"))
	float CrossingPurityBonus = 2.f;

	/** Rayon moyen de cet étage (cm). */
	UFUNCTION(BlueprintPure, Category = "Cave")
	float GetCaveRadius() const;

	/** Hauteur de roche de cet étage (cm). */
	UFUNCTION(BlueprintPure, Category = "Cave")
	float GetCaveHeight() const;

	/** Nombre de cœurs de cet étage. */
	UFUNCTION(BlueprintPure, Category = "Cave")
	int32 GetHeartCount() const;

	/** Nombre de filons qui débouchent dans la salle. */
	UFUNCTION(BlueprintPure, Category = "Cave")
	int32 GetLinkedCount() const;

	/** Centre de chaque cœur dans le monde. Les premiers sont ceux reliés à la salle. */
	UFUNCTION(BlueprintPure, Category = "Cave")
	TArray<FVector> GetHeartLocations() const;

	/** Endroits du monde où un filon débouche dans la salle. */
	UFUNCTION(BlueprintPure, Category = "Cave")
	TArray<FVector> GetOutcrops() const;

	/** Contrôle : nombre de cœurs qu'on atteint depuis la salle en suivant seulement du minerai. */
	UFUNCTION(BlueprintCallable, Category = "Cave")
	int32 CountReachableHearts() const;

	/** Différence de hauteur entre le sol de cet étage et celui du suivant (cm). */
	UFUNCTION(BlueprintPure, Category = "Cave")
	float GetDropToNextFloor() const;

	/** Place de l'ascenseur à cet étage : au sol, au milieu de son puits, l'axe X vers la salle. */
	UFUNCTION(BlueprintPure, Category = "Cave")
	FTransform GetElevatorTransform() const;

	/** Dureté de la roche de cet étage. */
	virtual float GetRockHardness() const override;

protected:
	/** Event : fait apparaître les cœurs. */
	virtual void BeginPlay() override;

	/** Remplit la grotte : salle, contour, cavités et filons. */
	virtual void Generate() override;

	/** Matériau d'un contenu, selon le thème de l'étage. */
	virtual UMaterialInterface* GetContentMaterial(uint8 Content) const override;

	/** Minerai de l'étage. */
	virtual TSubclassOf<ASFMineralBase> GetSeamMineral(int32 SeamIndex) const override;

private:
	/** Thème de cet étage, ou nul s'il n'y en a aucun. */
	const FSFCaveTheme* GetTheme() const;

	/** Un puits d'ascenseur, dans le repère de cet étage. */
	struct FShaft
	{
		/** Direction du puits vu du centre de la salle, et distance de son axe. */
		float Angle = 0.f;
		float AxisDistance = 0.f;

		/** Hauteurs où le puits commence et finit. */
		float Bottom = 0.f;
		float Top = 0.f;

		FVector2D Axis = FVector2D::ZeroVector;
	};

	float GetRadiusOf(int32 Floor) const;
	float GetHeightOf(int32 Floor) const;

	/** Calcule le puits de l'ascenseur. */
	FShaft MakeShaft() const;

	/** Distance au puits et à sa porte : négative dedans. bShell est faux du côté de la salle, qui reste ouverte. */
	float GetShaftDistance(const FShaft& Shaft, const FVector& Point, bool& bShell) const;

	/** Hauteur du plafond de la salle à cette distance du centre. */
	float GetCeilingHeight(float Distance) const;

	/** Jusqu'où la roche est incassable au-dessus du bord de la salle. */
	float GetCollarRadius() const { return RoomRadius + WallVariation + 120.f; }

	/** Rayon du cylindre que les filons contournent. */
	float GetShaftClearance() const;

	/** Pour chaque cœur : peut-on l'atteindre depuis la salle en suivant seulement du minerai ? */
	TArray<bool> FindReachedHearts() const;

	/** Vrai si un trait droit entre deux points traverse un puits d'ascenseur. */
	bool CrossesShaft(const FVector& From, const FVector& To) const;

	/** Puits d'ascenseur qui traversent cet étage. */
	TArray<FShaft> Shafts;

	/** Rayon du contour incassable dans cette direction. */
	float GetOuterEdge(float Angle) const;

	/** Rayon de la salle dans cette direction. */
	float GetRoomEdge(float Angle) const;

	/** Tire la place des cœurs : un par côté, à des hauteurs différentes, puis le reste au plus large. */
	void PlaceHearts(FRandomStream& Random);

	/** Trace tous les filons. */
	void TraceVeins(FRandomStream& Random);

	/** Chemin sinueux entre deux points. */
	TArray<FVector> MakePath(const FVector& Start, const FVector& End, FRandomStream& Random) const;

	/** Comble les sauts d'un chemin, en tournant autour des puits d'ascenseur : un filon n'est jamais coupé. */
	TArray<FVector> FillGaps(const TArray<FVector>& Path) const;

	/** Branche au hasard partant d'un point. */
	TArray<FVector> MakeBranch(const FVector& Start, FRandomStream& Random) const;

	/** Ramène un point dans la roche creusable, hors de la salle. */
	FVector KeepInRock(const FVector& Point) const;

	/** Change en minerai la roche le long d'un chemin. */
	void PaintVein(const TArray<FVector>& Path, float StartRadius, float EndRadius, TArray<uint8>& PathOf, uint8 PathId);

	/** Centre des cœurs, dans le repère de l'acteur. */
	TArray<FVector> Hearts;

	/** Retient le début d'un filon, du cœur jusque dans la roche : un fil de lumière le suivra. */
	void AddThread(int32 HeartIndex, const TArray<FVector>& Path);

	/** Début des filons de chaque cœur, dans le repère de l'acteur. */
	TArray<TArray<TArray<FVector>>> Threads;

	/** Débouchés des filons dans la salle, dans le repère de l'acteur. */
	TArray<FVector> Outcrops;
};
