// SpellForge - contrat partagé (sf-01-core). Voir docs/contracts.md.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "SFMineable.generated.h"

/** Interface UObject (réflexion) de ISFMineable. Ne pas utiliser directement : voir ISFMineable. */
UINTERFACE(MinimalAPI, BlueprintType)
class USFMineable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Tout ce qui peut être miné : gisements (sf-03).
 * Appelée par la pioche du joueur (sf-02) et par les foreuses (sf-03).
 */
class SPELLFORGE_API ISFMineable
{
	GENERATED_BODY()

public:
	/**
	 * Inflige des dégâts d'extraction. Fait apparaître une géode quand les PV tombent à 0.
	 * @param Damage       Dégâts infligés par la pioche ou la foreuse.
	 * @param ShinyChance  Probabilité (0-1) que la géode générée soit brillante.
	 * @param Source       Acteur à l'origine du coup (joueur ou foreuse).
	 * @return true si une géode a été générée par ce coup.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SpellForge|Mining")
	bool ApplyMiningDamage(float Damage, float ShinyChance, AActor* Source);
};
