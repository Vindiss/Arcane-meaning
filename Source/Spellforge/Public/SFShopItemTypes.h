// Table des articles de boutique : une ligne par article (DataTable DT_ShopItems). Le nom de ligne est l'identifiant de l'article.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Templates/SubclassOf.h"
#include "SFShopObjectiveTypes.h"
#include "SFShopItemTypes.generated.h"

class UStaticMesh;

/** Étagère d'une boutique, nommée vue depuis l'entrée en regardant le comptoir. */
UENUM(BlueprintType)
enum class ESFShopShelf : uint8
{
	LeftEntrance = 0 UMETA(DisplayName = "1 - Gauche, près de l'entrée"),
	LeftMiddle = 1 UMETA(DisplayName = "2 - Gauche, au milieu"),
	LeftBack = 2 UMETA(DisplayName = "3 - Gauche, au fond"),
	RightBack = 3 UMETA(DisplayName = "4 - Droite, au fond"),
	RightMiddle = 4 UMETA(DisplayName = "5 - Droite, au milieu"),
	RightEntrance = 5 UMETA(DisplayName = "6 - Droite, près de l'entrée")
};

/** Rangée d'une étagère. */
UENUM(BlueprintType)
enum class ESFShopRow : uint8
{
	Bottom = 0 UMETA(DisplayName = "Bas"),
	Middle = 1 UMETA(DisplayName = "Milieu"),
	Top = 2 UMETA(DisplayName = "Haut")
};

/** Un article de boutique : ce qu'on vend, ce qu'il faut pour le débloquer et où il est exposé. */
USTRUCT(BlueprintType)
struct FSFShopItemRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Étage de la boutique qui vend l'article, et du chaudron qui le débloque. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Article", meta = (DisplayName = "Étage", ClampMin = "1"))
	int32 Floor = 1;

	/** Rang dans le chaudron de cet étage : le plus petit se débloque en premier. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Article", meta = (DisplayName = "Ordre chaudron"))
	int32 CauldronOrder = 0;

	/** Nom affiché sur le présentoir. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Article", meta = (DisplayName = "Nom"))
	FText ItemName;

	/** Prix en pièces. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Article", meta = (DisplayName = "Prix", ClampMin = "0"))
	int32 Price = 0;

	/** Objet libéré quand la sphère payée se brise (vide pour une potion). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Article", meta = (DisplayName = "Objet débloqué"))
	TSubclassOf<AActor> ItemClass;

	/** Mesh affiché dans l'orbe (ou dans la fiole d'une potion). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Article", meta = (DisplayName = "Mesh dans l'orbe"))
	TObjectPtr<UStaticMesh> MiniatureMesh;

	/** Minerais à livrer au chaudron (liste vide : article disponible dès le départ). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Deblocage", meta = (DisplayName = "Demande"))
	TArray<FSFShopRequirement> Requirements;

	/** Étagère d'exposition. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Emplacement", meta = (DisplayName = "Étagère"))
	ESFShopShelf Shelf = ESFShopShelf::LeftEntrance;

	/** Rangée sur l'étagère. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Emplacement", meta = (DisplayName = "Rangée"))
	ESFShopRow Row = ESFShopRow::Bottom;

	/** Place sur la rangée, de 1 à 3 de gauche à droite face à l'étagère. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Emplacement", meta = (DisplayName = "Place", ClampMin = "1", ClampMax = "3"))
	int32 Place = 1;

	/** Vrai si l'article est une potion (amélioration à achat unique). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Potion", meta = (DisplayName = "Potion"))
	bool bPotion = false;

	/** Identifiant de l'amélioration achetée avec la potion. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Potion", meta = (DisplayName = "Amélioration"))
	FName UpgradeId;
};
