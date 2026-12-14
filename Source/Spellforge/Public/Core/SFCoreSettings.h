// SpellForge - réglages projet du socle (sf-01-core). Éditables dans Project Settings > Game > SpellForge.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "SFCoreSettings.generated.h"

class UDataTable;
class UCurveFloat;

/**
 * Réglages globaux du socle : tables de données, formule de vente, sauvegarde.
 * Stockés dans Config/DefaultGame.ini, section [/Script/Spellforge.SFCoreSettings].
 * Lecture C++ : GetDefault<USFCoreSettings>().
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "SpellForge"))
class SPELLFORGE_API USFCoreSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Constructeur : range les réglages dans la catégorie « Game ». */
	USFCoreSettings();

	/** Table des minerais (lignes FSFOreDefinition, nom de ligne = nom du tag, ex. « Ore.Coal »). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Data", meta = (RequiredAssetDataTags = "RowStructure=/Script/Spellforge.SFOreDefinition"))
	TSoftObjectPtr<UDataTable> OresTable;

	/** Table des articles de boutique (lignes FSFShopItemRow). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Data", meta = (RequiredAssetDataTags = "RowStructure=/Script/Spellforge.SFShopItemRow"))
	TSoftObjectPtr<UDataTable> ShopItemsTable;

	/** Facteur de prix selon la pureté (X = pureté 0-10, Y = multiplicateur). Vide : facteur 1.0. */
	// TODO-DESIGN : valeur provisoire (formule de vente non définie)
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Economy")
	TSoftObjectPtr<UCurveFloat> PurityMultiplierCurve;

	/** Multiplicateur de prix d'un minerai brillant (GDD §7.4 : ×2). */
	// TODO-DESIGN : valeur provisoire (formule de vente non définie)
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Economy", meta = (ClampMin = "0"))
	float ShinyMultiplier = 2.f;

	/** Intervalle de la sauvegarde automatique, en secondes de jeu non pausé (GDD §18.1 : 15 min). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Save", meta = (ClampMin = "10", Units = "s"))
	float AutoSaveIntervalSeconds = 900.f;

	/** Nom du slot de sauvegarde du premier emplacement ; les suivants ajoutent « _2 », « _3 »… */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Save")
	FString SaveSlotName = TEXT("SpellForge_Save");

	/** Index utilisateur du slot de sauvegarde. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Save", meta = (ClampMin = "0"))
	int32 SaveUserIndex = 0;

	/** Nombre d'emplacements de sauvegarde proposés au joueur. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Save", meta = (ClampMin = "1", ClampMax = "8"))
	int32 SaveSlotCount = 4;
};
