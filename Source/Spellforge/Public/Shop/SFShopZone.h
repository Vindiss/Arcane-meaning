// SpellForge - boutique (sf-05) : volume commun aux zones d'achat et de livraison.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFShopZone.generated.h"

class UBoxComponent;
class UTextRenderComponent;

/**
 * Base des zones de boutique : une boîte examinée périodiquement et un panneau.
 * La recherche se fait par requête physique (canaux SF_Grabbable et SF_Ore), sans événement d'overlap à configurer.
 */
UCLASS(Abstract)
class SPELLFORGE_API ASFShopZone : public AActor
{
	GENERATED_BODY()

public:
	/** Crée la boîte et le panneau. */
	ASFShopZone();

	/** Examine le contenu de la zone. Appelée à chaque Tick. */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Shop")
	virtual void ProcessZone() PURE_VIRTUAL(ASFShopZone::ProcessZone, );

	/**
	 * Lance ProcessZone périodiquement.
	 * @param DeltaSeconds  Temps écoulé.
	 */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/**
	 * Acteurs saisissables ou minerais dont le corps touche la boîte.
	 * @return Liste sans doublon.
	 */
	TArray<AActor*> FindActorsInZone() const;

	/** Volume de la zone, sans collision (sert de gabarit à la requête). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Shop")
	TObjectPtr<UBoxComponent> Volume;

	/** Panneau affiché dans le monde. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Shop")
	TObjectPtr<UTextRenderComponent> Label;
};
