// SpellForge - Gameplay Tags natifs partagés (sf-01-core). Voir docs/contracts.md.
// Les mêmes tags sont listés dans Config/DefaultGameplayTags.ini pour l'éditeur.

#pragma once

#include "NativeGameplayTags.h"

/** Tags natifs du projet. Usage C++ : SFGameplayTags::Ore_Coal (conversion implicite en FGameplayTag). */
namespace SFGameplayTags
{
	// --- Minerais ---
	/** Charbon (étage 1). */
	SPELLFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ore_Coal);
	/** Fer (étage 2). */
	SPELLFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Ore_Iron);

	// --- Objets transformés ---
	/** Lingot de fer, produit au feu de camp. */
	SPELLFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Item_Ingot_Iron);

	// --- Machines ---
	/** Pierre de vent (propulse les objets). */
	SPELLFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Machine_WindStone);
	/** Feu de camp (fonte des lingots). */
	SPELLFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Machine_Campfire);
	/** Plaque de construction. */
	SPELLFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Machine_Plate);

	// --- Améliorations ---
	/** Dégâts de la pioche. */
	SPELLFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Upgrade_Pickaxe_Damage);
	/** Chance de brillance de la pioche. */
	SPELLFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Upgrade_Pickaxe_Shiny);
	/** Dégâts des foreuses. */
	SPELLFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Upgrade_Drill_Damage);
	/** Chance de brillance des foreuses. */
	SPELLFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Upgrade_Drill_Shiny);
	/** Puissance de lancer du joueur. */
	SPELLFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Upgrade_Throw_Power);
	/** Grille de construction. */
	SPELLFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Upgrade_Build_Grid);
	/** Stabilisation des constructions. */
	SPELLFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Upgrade_Build_Stabilization);
	/** Accès à l'étage 2. */
	SPELLFORGE_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Upgrade_Floor_2);
}
