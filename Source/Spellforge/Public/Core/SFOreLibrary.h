// SpellForge - fonctions utilitaires partagées sur les minerais (sf-01-core). Voir docs/contracts.md.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Core/SFCoreTypes.h"
#include "Core/SFDataTableRows.h"
#include "SFOreLibrary.generated.h"

/** Fonctions statiques utilisables en C++ et en Blueprint pour créer et tester des minerais, et calculer le prix d'un article. */
UCLASS()
class SPELLFORGE_API USFOreLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Crée une instance de minerai en clampant la pureté dans [0, 10].
	 * @param OreType      Tag du minerai (Ore.Coal, Ore.Iron, Item.Ingot.Iron…).
	 * @param Purity       Pureté souhaitée, clampée dans [0, 10].
	 * @param bShiny       Brillance.
	 * @param Temperature  Température initiale en °C.
	 * @return Instance prête à l'emploi.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Ore", meta = (Categories = "Ore,Item"))
	static FSFOreInstance MakeOreInstance(FGameplayTag OreType, int32 Purity, bool bShiny = false, float Temperature = 0.f);

	/**
	 * Ramène une pureté dans [0, 10].
	 * @param Purity  Pureté brute.
	 * @return Pureté clampée.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Ore")
	static int32 ClampPurity(int32 Purity);

	/**
	 * Indique si un minerai compte pour un objectif de livraison (bon type, pureté >= MinPurity).
	 * @param Ore        Minerai livré.
	 * @param Objective  Objectif à tester.
	 * @return true si la livraison compte.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Ore")
	static bool DoesOreMeetObjective(const FSFOreInstance& Ore, const FSFDeliveryObjective& Objective);

	/**
	 * Cherche la définition d'un minerai dans la table DT_Ores déclarée dans les réglages projet (SpellForge > OresTable).
	 * @param OreType     Tag du minerai ; la ligne cherchée porte le nom complet du tag.
	 * @param OutDefinition  Définition trouvée (inchangée si absente).
	 * @return true si la ligne existe.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Ore", meta = (Categories = "Ore,Item"))
	static bool GetOreDefinition(FGameplayTag OreType, FSFOreDefinition& OutDefinition);

	/**
	 * Prix du prochain exemplaire d'un article de boutique : Price × PricePerPurchaseMultiplier ^ PurchaseCount, arrondi.
	 * @param ShopItem       Ligne de DT_ShopItems.
	 * @param PurchaseCount  Exemplaires déjà achetés (USFProgressionSubsystem::GetPurchaseCount).
	 * @return Prix à payer (>= 0).
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Shop")
	static int64 ComputeShopItemPrice(const FSFShopItemRow& ShopItem, int32 PurchaseCount);
};
