// SpellForge - contrat partagé (sf-01-core). Voir docs/contracts.md.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "SFInteractable.generated.h"

/** Interface UObject (réflexion) de ISFInteractable. Ne pas utiliser directement : voir ISFInteractable. */
UINTERFACE(MinimalAPI, BlueprintType)
class USFInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Tout ce que le joueur peut actionner avec la touche d'interaction :
 * levier d'ascenseur (sf-04), parchemin et zones de boutique (sf-05), machines (sf-06).
 * Appelée par le joueur (sf-02) via ISFInteractable::Execute_…
 */
class SPELLFORGE_API ISFInteractable
{
	GENERATED_BODY()

public:
	/**
	 * Déclenche l'interaction (actionner le levier, ouvrir la boutique, allumer une machine…).
	 * Appelée par le joueur après avoir vérifié CanInteract.
	 * @param InteractingActor  Acteur qui interagit (en général le pawn du joueur).
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SpellForge|Interaction")
	void Interact(AActor* InteractingActor);

	/**
	 * Texte affiché quand le joueur vise l'objet (ex. « Actionner le levier »).
	 * @return Texte localisable de l'action proposée ; vide si rien à afficher.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SpellForge|Interaction")
	FText GetInteractionText() const;

	/**
	 * Indique si l'interaction est possible maintenant (ex. levier bloqué pendant que l'ascenseur bouge).
	 * @param InteractingActor  Acteur qui souhaite interagir.
	 * @return true si Interact peut être appelée.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SpellForge|Interaction")
	bool CanInteract(AActor* InteractingActor) const;
};
