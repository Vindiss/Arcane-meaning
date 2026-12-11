// SpellForge - contrat partagé (sf-01-core). Voir docs/contracts.md.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "SFGrabbable.generated.h"

/** Interface UObject (réflexion) de ISFGrabbable. Ne pas utiliser directement : voir ISFGrabbable. */
UINTERFACE(MinimalAPI, BlueprintType)
class USFGrabbable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Objet physique que le joueur peut saisir, porter et lancer :
 * géodes et lingots (sf-03), objets de construction (sf-06). Appelée par le joueur (sf-02).
 */
class SPELLFORGE_API ISFGrabbable
{
	GENERATED_BODY()

public:
	/**
	 * Indique si l'objet peut être saisi maintenant (ex. lingot trop chaud, objet déjà tenu).
	 * @return true si le joueur peut le prendre.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SpellForge|Grab")
	bool CanBeGrabbed() const;

	/**
	 * Notifie l'objet qu'il vient d'être saisi. Déclenché par le joueur au moment de la prise.
	 * @param Grabber  Acteur qui tient désormais l'objet.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SpellForge|Grab")
	void OnGrabbed(AActor* Grabber);

	/**
	 * Notifie l'objet qu'il vient d'être lâché ou lancé. Déclenché par le joueur au relâchement.
	 * Nommée OnGrabReleased (et non OnReleased) pour ne pas entrer en conflit avec le délégué AActor::OnReleased.
	 * @param Velocity  Vitesse (cm/s) transmise à l'objet ; zéro pour un simple lâcher.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SpellForge|Grab")
	void OnGrabReleased(FVector Velocity);
};
