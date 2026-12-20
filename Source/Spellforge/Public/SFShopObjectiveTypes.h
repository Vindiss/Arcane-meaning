// Types partagés des objectifs de livraison de la boutique (exigences d'un article et lignes affichées sur l'écran).
#pragma once

#include "CoreMinimal.h"
#include "SFShopObjectiveTypes.generated.h"

/** Une exigence d'un objectif : une quantité de géodes d'un minerai, d'une pureté minimale. */
USTRUCT(BlueprintType)
struct FSFShopRequirement
{
	GENERATED_BODY()

	/** Type de minerai demandé (par exemple Coal ou Iron). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Requirement")
	FName OreType;

	/** Nombre de géodes à livrer. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Requirement", meta = (ClampMin = "1"))
	int32 Quantity = 1;

	/** Pureté minimale (0 à 10) : seules les géodes qui l'atteignent ou la dépassent comptent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Requirement", meta = (ClampMin = "0", ClampMax = "10"))
	int32 MinPurity = 0;
};

/** Une ligne de l'écran : une exigence de l'objectif en cours et sa progression. */
USTRUCT(BlueprintType)
struct FSFShopObjectiveEntry
{
	GENERATED_BODY()

	/** Identifiant de l'emplacement (article à débloquer). */
	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	FName SlotId;

	/** Nom de l'article à débloquer. */
	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	FText ItemName;

	/** Type de minerai demandé. */
	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	FName OreType;

	/** Pureté minimale demandée (0 : aucune). */
	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	int32 MinPurity = 0;

	/** Quantité à livrer. */
	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	int32 Required = 0;

	/** Quantité déjà livrée pour cette exigence (comptée seulement pendant que l'objectif est en cours). */
	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	int32 Delivered = 0;

	/** Vrai si l'article est déjà débloqué. */
	UPROPERTY(BlueprintReadOnly, Category = "Shop")
	bool bUnlocked = false;
};
