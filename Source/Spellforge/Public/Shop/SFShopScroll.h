// SpellForge - boutique (sf-05) : parchemin magique qui ouvre la boutique d'un étage.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SFInteractable.h"
#include "SFShopScroll.generated.h"

/**
 * Parchemin de boutique : point d'entrée C++ de BP_MagicShop. N'a volontairement aucun composant, pour que le
 * reparentage garde ceux du Blueprint. L'animation et l'ouverture du passage se font dans OnShopOpened.
 * L'état « ouvert » n'est pas sauvegardé : la porte du niveau ne l'est pas non plus, on réutilise le parchemin.
 */
UCLASS()
class SPELLFORGE_API ASFShopScroll : public AActor, public ISFInteractable
{
	GENERATED_BODY()

public:
	/** Crée le parchemin avec son texte d'interaction par défaut. */
	ASFShopScroll();

	/**
	 * Ouvre la boutique : déclenche OnShopOpened. Appelée par Interact, ou par un Blueprint.
	 * @param Opener  Acteur qui ouvre (en général le joueur).
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Shop")
	void OpenShop(AActor* Opener);

	/**
	 * Indique si la boutique a déjà été ouverte depuis le chargement du niveau.
	 * @return true après le premier OpenShop.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Shop")
	bool IsShopOpened() const { return bShopOpened; }

	/**
	 * Interaction du joueur : ouvre la boutique. Appelée par le joueur (sf-02).
	 * @param InteractingActor  Acteur qui interagit.
	 */
	virtual void Interact_Implementation(AActor* InteractingActor) override;

	/**
	 * Texte affiché quand le joueur vise le parchemin.
	 * @return InteractionText.
	 */
	virtual FText GetInteractionText_Implementation() const override;

	/**
	 * Le parchemin est toujours utilisable.
	 * @param InteractingActor  Acteur qui souhaite interagir.
	 * @return true.
	 */
	virtual bool CanInteract_Implementation(AActor* InteractingActor) const override;

	/** Étage de la boutique ouverte par ce parchemin (une boutique par étage). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Shop", meta = (ClampMin = "0"))
	int32 FloorNumber = 1;

	/** Texte d'interaction. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Shop")
	FText InteractionText;

protected:
	/**
	 * Event Blueprint : la boutique vient d'être ouverte (animation du parchemin, ouverture du passage).
	 * Déclenché par OpenShop, à chaque utilisation.
	 * @param Opener      Acteur qui ouvre.
	 * @param bFirstTime  true pour la première utilisation depuis le chargement du niveau.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Shop")
	void OnShopOpened(AActor* Opener, bool bFirstTime);

private:
	/** Vrai après la première ouverture. */
	bool bShopOpened = false;
};
