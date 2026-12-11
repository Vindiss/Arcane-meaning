// SpellForge - contrat partagé (sf-01-core). Voir docs/contracts.md.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Core/SFCoreTypes.h"
#include "SFSellable.generated.h"

/** Interface UObject (réflexion) de ISFSellable. Ne pas utiliser directement : voir ISFSellable. */
UINTERFACE(MinimalAPI, BlueprintType)
class USFSellable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Objet vendable ou livrable : géodes et lingots (sf-03, sf-06).
 * Lue par l'ascenseur (sf-04) au moment de la vente et par la zone de livraison de la boutique (sf-05).
 */
class SPELLFORGE_API ISFSellable
{
	GENERATED_BODY()

public:
	/**
	 * Décrit le minerai porté par cet objet (type, pureté, brillance, température).
	 * @return Instance de minerai ; la pureté doit déjà être dans [0, 10].
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SpellForge|Ore")
	FSFOreInstance GetOreInstance() const;
};
