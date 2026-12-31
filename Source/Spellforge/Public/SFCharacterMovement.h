// Déplacement du joueur au contact des objets physiques. S'applique à tous les objets, sans réglage de masse.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "SFCharacterMovement.generated.h"

/**
 * Règles :
 * - petit objet libre (minerai, lingot, outil...) : le joueur le traverse et l'écarte doucement du pied ;
 * - gros objet libre (construction non figée...) : solide, poussé lentement, et immobile quand on marche dessus ;
 * - objet figé ou décor : comportement normal.
 */
UCLASS()
class SPELLFORGE_API USFCharacterMovement : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	/** Demi-largeur (cm) sous laquelle un objet libre est « petit » : le joueur passe à travers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loose Objects", meta = (ClampMin = "0"))
	float SmallObjectSize = 35.f;

	/** Vitesse (cm/s) donnée aux petits objets écartés du pied. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loose Objects", meta = (ClampMin = "0"))
	float NudgeSpeed = 90.f;

	/** Vitesse maximale (cm/s) d'un gros objet poussé par le joueur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loose Objects", meta = (ClampMin = "0"))
	float PushSpeed = 120.f;

	/** Masse (kg) au-delà de laquelle un gros objet se pousse de plus en plus lentement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Loose Objects", meta = (ClampMin = "1"))
	float PushFullSpeedMass = 100.f;

	/** Event : repère les objets libres proches avant de déplacer le joueur. */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Suit le support, mais un objet libre qui tourne ne fait pas tourner la caméra. */
	virtual void UpdateBasedMovement(float DeltaSeconds) override;

	/** Vitesse gardée en quittant le support : aucune si c'est un objet libre. */
	virtual FVector GetImpartedMovementBaseVelocity() const override;

protected:
	/** Event : retire la capsule de la simulation physique. */
	virtual void BeginPlay() override;

	/** Pousse un gros objet à vitesse limitée, quelle que soit sa masse. */
	virtual void ApplyImpactPhysicsForces(const FHitResult& Impact, const FVector& ImpactAcceleration, const FVector& ImpactVelocity) override;

	/** Le poids du joueur n'appuie pas sur les objets libres. */
	virtual void ApplyDownwardForce(float DeltaSeconds) override {}

	/** Remplacée par les règles ci-dessus. */
	virtual void ApplyRepulsionForce(float DeltaSeconds) override {}

private:
	/** Corps simulé auquel appartient ce composant, ou nul s'il ne bouge pas librement. */
	static FBodyInstance* GetLooseBody(const UPrimitiveComponent* Component);

	/** Vrai si le joueur se tient sur cet acteur. */
	bool IsStandingOn(const AActor* Actor) const;

	/** Vrai si le support actuel est un objet libre. */
	bool IsBaseLoose() const;

	/** Vrai si le joueur doit traverser ce corps. */
	bool IsSmall(const FBodyInstance& Body) const;

	/** Met à jour la liste des petits objets traversés et écarte ce qui touche le joueur. */
	void UpdateLooseObjects();

	/** Amène la vitesse du corps à cette valeur dans cette direction, sans jamais le freiner. */
	static void RaiseSpeed(FBodyInstance& Body, const FVector& Direction, float Speed);

	/** Petits objets actuellement traversés par le joueur. */
	TSet<TWeakObjectPtr<UPrimitiveComponent>> Ignored;
};
