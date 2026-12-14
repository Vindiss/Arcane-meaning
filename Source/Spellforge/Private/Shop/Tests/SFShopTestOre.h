// SpellForge - minerai factice pour les tests de la boutique (sf-05).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SFCoreTypes.h"
#include "Core/SFGrabbable.h"
#include "Core/SFSellable.h"
#include "SFShopTestOre.generated.h"

class USphereComponent;

/** Minerai minimal : une sphère de type SF_Ore, vendable et saisissable. */
UCLASS(NotPlaceable, Transient)
class ASFShopTestOre : public AActor, public ISFSellable, public ISFGrabbable
{
	GENERATED_BODY()

public:
	/** Crée la sphère de collision. */
	ASFShopTestOre();

	/**
	 * Minerai porté.
	 * @return Ore.
	 */
	virtual FSFOreInstance GetOreInstance_Implementation() const override { return Ore; }

	/**
	 * Indique si le minerai est libre.
	 * @return true si bHeld est faux.
	 */
	virtual bool CanBeGrabbed_Implementation() const override { return !bHeld; }

	/** Minerai porté. */
	FSFOreInstance Ore;

	/** Simule la prise par le joueur. */
	bool bHeld = false;

	/** Corps de collision. */
	UPROPERTY()
	TObjectPtr<USphereComponent> Sphere;
};
