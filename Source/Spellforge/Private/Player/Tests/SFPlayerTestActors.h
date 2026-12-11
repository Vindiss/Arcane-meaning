// SpellForge - acteurs factices pour les tests d'automatisation du joueur (sf-02).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SFGrabbable.h"
#include "Core/SFInteractable.h"
#include "Core/SFMineable.h"
#include "SFPlayerTestActors.generated.h"

class UBoxComponent;

/** Cube physique saisissable, qui mémorise les notifications reçues. Réservé aux tests. */
UCLASS(Transient, NotPlaceable, NotBlueprintable, HideDropdown)
class ASFTestGrabbable : public AActor, public ISFGrabbable
{
	GENERATED_BODY()

public:
	/** Constructeur : crée un cube simulé au profil SF_Grabbable. */
	ASFTestGrabbable();

	/**
	 * @return Valeur de bAcceptsGrab.
	 */
	virtual bool CanBeGrabbed_Implementation() const override { return bAcceptsGrab; }

	/**
	 * Compte les prises.
	 * @param Grabber  Porteur.
	 */
	virtual void OnGrabbed_Implementation(AActor* Grabber) override;

	/**
	 * Compte les relâchements et mémorise la vitesse.
	 * @param Velocity  Vitesse reçue.
	 */
	virtual void OnGrabReleased_Implementation(FVector Velocity) override;

	/** Cube racine. */
	UPROPERTY()
	TObjectPtr<UBoxComponent> Box;

	/** Réponse renvoyée par CanBeGrabbed. */
	bool bAcceptsGrab = true;
	/** Nombre de prises. */
	int32 GrabCount = 0;
	/** Nombre de relâchements. */
	int32 ReleaseCount = 0;
	/** Dernière vitesse de relâchement. */
	FVector LastVelocity = FVector::ZeroVector;
};

/** Objet interactif factice. Réservé aux tests. */
UCLASS(Transient, NotPlaceable, NotBlueprintable, HideDropdown)
class ASFTestInteractable : public AActor, public ISFInteractable
{
	GENERATED_BODY()

public:
	/**
	 * Compte les interactions et mémorise l'auteur.
	 * @param InteractingActor  Auteur.
	 */
	virtual void Interact_Implementation(AActor* InteractingActor) override;

	/**
	 * @return Texte vide.
	 */
	virtual FText GetInteractionText_Implementation() const override { return FText::GetEmpty(); }

	/**
	 * @param InteractingActor  Auteur potentiel.
	 * @return Valeur de bAccepts.
	 */
	virtual bool CanInteract_Implementation(AActor* InteractingActor) const override { return bAccepts; }

	/** Réponse renvoyée par CanInteract. */
	bool bAccepts = true;
	/** Nombre d'interactions. */
	int32 InteractCount = 0;
	/** Dernier auteur. */
	TWeakObjectPtr<AActor> LastInteractingActor;
};

/** Gisement factice. Réservé aux tests. */
UCLASS(Transient, NotPlaceable, NotBlueprintable, HideDropdown)
class ASFTestMineable : public AActor, public ISFMineable
{
	GENERATED_BODY()

public:
	/**
	 * Mémorise les paramètres du coup.
	 * @param Damage       Dégâts.
	 * @param ShinyChance  Chance de brillance.
	 * @param Source       Auteur.
	 * @return Toujours false.
	 */
	virtual bool ApplyMiningDamage_Implementation(float Damage, float ShinyChance, AActor* Source) override;

	/** Nombre de coups reçus. */
	int32 HitCount = 0;
	/** Derniers dégâts. */
	float LastDamage = 0.f;
	/** Dernière chance de brillance. */
	float LastShinyChance = 0.f;
	/** Dernier auteur. */
	TWeakObjectPtr<AActor> LastSource;
};
