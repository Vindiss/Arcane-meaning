// SpellForge - Gameplay Tags natifs partagés (sf-01-core).

#include "Core/SFGameplayTags.h"

namespace SFGameplayTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ore_Coal, "Ore.Coal", "Charbon (étage 1)");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Ore_Iron, "Ore.Iron", "Fer (étage 2)");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Item_Ingot_Iron, "Item.Ingot.Iron", "Lingot de fer, produit au feu de camp");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Machine_WindStone, "Machine.WindStone", "Pierre de vent");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Machine_Campfire, "Machine.Campfire", "Feu de camp");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Machine_Plate, "Machine.Plate", "Plaque de construction");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Upgrade_Pickaxe_Damage, "Upgrade.Pickaxe.Damage", "Dégâts de la pioche");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Upgrade_Pickaxe_Shiny, "Upgrade.Pickaxe.Shiny", "Chance de brillance de la pioche");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Upgrade_Drill_Damage, "Upgrade.Drill.Damage", "Dégâts des foreuses");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Upgrade_Drill_Shiny, "Upgrade.Drill.Shiny", "Chance de brillance des foreuses");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Upgrade_Throw_Power, "Upgrade.Throw.Power", "Puissance de lancer");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Upgrade_Build_Grid, "Upgrade.Build.Grid", "Grille de construction");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Upgrade_Build_Stabilization, "Upgrade.Build.Stabilization", "Stabilisation des constructions");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Upgrade_Floor_2, "Upgrade.Floor.2", "Accès à l'étage 2");
}
