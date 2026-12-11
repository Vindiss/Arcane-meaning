// SpellForge - tests de l'ascenseur (sf-04) : objet vendable minimal.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SFSellable.h"
#include "SFElevatorTestSellable.generated.h"

class USphereComponent;

/** Géode factice pour les tests : une sphère au profil SF_Ore, sans physique ni mesh. */
UCLASS(NotPlaceable, NotBlueprintable, Transient)
class ASFElevatorTestSellable : public AActor, public ISFSellable
{
	GENERATED_BODY()

public:
	/** Constructeur : crée la sphère de collision. */
	ASFElevatorTestSellable();

	/**
	 * Minerai porté par l'objet.
	 * @return Ore.
	 */
	virtual FSFOreInstance GetOreInstance_Implementation() const override { return Ore; }

	/** Minerai renvoyé à la vente. */
	UPROPERTY(VisibleAnywhere, Category = "SpellForge|Test")
	FSFOreInstance Ore;

private:
	/** Collision détectée par le volume de l'ascenseur. */
	UPROPERTY(VisibleAnywhere, Category = "SpellForge|Test")
	TObjectPtr<USphereComponent> Sphere;
};
