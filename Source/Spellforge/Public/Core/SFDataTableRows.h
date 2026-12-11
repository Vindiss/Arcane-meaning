// SpellForge - contrats partagés (sf-01-core) : lignes de DataTable. Voir docs/contracts.md.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Core/SFCoreTypes.h"
#include "SFDataTableRows.generated.h"

class UStaticMesh;

/**
 * Ligne de DT_Ores : définition d'un type de minerai ou d'objet vendable.
 * Convention : le nom de ligne est le nom complet du tag (ex. « Ore.Coal », « Item.Ingot.Iron »).
 * Lue via USFOreLibrary::GetOreDefinition.
 */
USTRUCT(BlueprintType)
struct SPELLFORGE_API FSFOreDefinition : public FTableRowBase
{
	GENERATED_BODY()

	/** Nom affiché au joueur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Ore")
	FText DisplayName;

	/** Étage où ce minerai apparaît (0 = cave de départ). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Ore", meta = (ClampMin = "0"))
	int32 Floor = 1;

	/** Points de vie d'un gisement de ce minerai. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Ore", meta = (ClampMin = "0"))
	float DepositHP = 100.f;

	/** Masse physique d'une géode, en kg. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Ore", meta = (ClampMin = "0"))
	float Mass = 10.f;

	/** Prix de base d'une unité, avant facteurs de pureté et de brillance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Ore", meta = (ClampMin = "0"))
	float BasePrice = 0.f;

	/** Peut être fondu en lingot au feu de camp. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Ore")
	bool bSmeltable = false;

	/** Se brise en cas de choc violent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Ore")
	bool bFragile = false;

	/** N'est pas soumis à la gravité. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Ore")
	bool bNoGravity = false;

	/** Mesh du cœur de la géode (la coque rocheuse est commune). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Ore")
	TSoftObjectPtr<UStaticMesh> CoreMesh;

	/** Couleur du cœur de la géode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Ore")
	FLinearColor CoreColor = FLinearColor::White;
};

/**
 * Ligne de DT_ShopItems : article vendu par la boutique d'un étage.
 * Lue par USFProgressionSubsystem (objectifs de déblocage) et par la boutique (sf-05).
 */
USTRUCT(BlueprintType)
struct SPELLFORGE_API FSFShopItemRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Identifiant unique de l'article. Si vide, le nom de ligne est utilisé. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Shop")
	FName ItemId;

	/** Nom affiché dans la boutique. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Shop")
	FText DisplayName;

	/** Étage de la boutique qui propose l'article. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Shop", meta = (ClampMin = "0"))
	int32 Floor = 1;

	/** Prix d'achat une fois l'article débloqué. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Shop", meta = (ClampMin = "0"))
	int32 Price = 0;

	/** Livraison nécessaire pour débloquer l'article (quantité 0 : débloqué d'office). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Shop")
	FSFDeliveryObjective UnlockObjective;

	/** Classe d'acteur livrée à l'achat (outil, machine, objet de construction…). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Shop")
	TSoftClassPtr<AActor> ItemClass;

	/**
	 * Identifiant effectif de l'article.
	 * @param RowName  Nom de la ligne dans la DataTable.
	 * @return ItemId s'il est renseigné, sinon RowName.
	 */
	FName GetEffectiveItemId(FName RowName) const
	{
		return ItemId.IsNone() ? RowName : ItemId;
	}
};
