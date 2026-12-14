// SpellForge - boutique (sf-05) : zone de livraison des objectifs.

#pragma once

#include "CoreMinimal.h"
#include "Core/SFCoreTypes.h"
#include "Shop/SFShopZone.h"
#include "SFDeliveryZone.generated.h"

class USFProgressionSubsystem;

/**
 * Les minerais (ISFSellable) lâchés ici comptent pour les objectifs de déblocage. Ils ne sont pas consommés.
 * Chaque acteur ne compte qu'une fois, quelle que soit la zone (tag d'acteur CountedTag).
 * La progression est sauvegardée par USFProgressionSubsystem.
 */
UCLASS()
class SPELLFORGE_API ASFDeliveryZone : public ASFShopZone
{
	GENERATED_BODY()

public:
	/** Tag d'acteur posé sur un minerai déjà compté. */
	static const FName CountedTag;

	/** Affiche le panneau par défaut. */
	ASFDeliveryZone();

	/**
	 * Fixe la progression utilisée (tests). En jeu, elle vient de la GameInstance.
	 * @param InProgression  Subsystem de progression.
	 */
	void SetProgression(USFProgressionSubsystem* InProgression);

	/** Compte les minerais lâchés dans la zone. */
	virtual void ProcessZone() override;

	/**
	 * Compte un minerai s'il ne l'a pas déjà été, n'est pas tenu et sert au moins un objectif.
	 * @param Actor  Acteur à livrer.
	 * @return true si la livraison a été comptée.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Shop")
	bool TryDeliver(AActor* Actor);

protected:
	/** Récupère la progression. */
	virtual void BeginPlay() override;

	/**
	 * Event Blueprint : un minerai vient d'être compté (son, effet). Déclenché par TryDeliver.
	 * @param Actor  Minerai, toujours présent dans le monde.
	 * @param Ore    Description du minerai.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Shop")
	void OnOreDelivered(AActor* Actor, const FSFOreInstance& Ore);

private:
	/** Progression du joueur. */
	UPROPERTY(Transient)
	TObjectPtr<USFProgressionSubsystem> Progression;
};
