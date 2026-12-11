// SpellForge - ascenseur (sf-04) : levier posé au sol près de l'ascenseur, un par étage.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SFInteractable.h"
#include "Elevator/SFElevatorTypes.h"
#include "SFElevatorLever.generated.h"

class ASFElevator;
class ASFElevatorStop;
class UStaticMeshComponent;

/**
 * Levier d'étage. Chaque actionnement joue un va-et-vient du manche, puis envoie, appelle ou ne fait rien
 * selon la situation de l'ascenseur. Le texte d'interaction explique ce qui va se passer.
 */
UCLASS()
class SPELLFORGE_API ASFElevatorLever : public AActor, public ISFInteractable
{
	GENERATED_BODY()

public:
	/** Constructeur : crée le socle, le pivot et le manche, et les textes par défaut. */
	ASFElevatorLever();

	/** Début de partie : trouve l'ascenseur du niveau si Elevator n'est pas renseigné. */
	virtual void BeginPlay() override;

	/**
	 * Anime le manche pendant le va-et-vient.
	 * @param DeltaSeconds  Temps écoulé depuis l'image précédente.
	 */
	virtual void Tick(float DeltaSeconds) override;

	/**
	 * Démarre le va-et-vient ; l'ascenseur n'est sollicité qu'à la fin. Appelée par le joueur (sf-02).
	 * @param InteractingActor  Pawn du joueur.
	 */
	virtual void Interact_Implementation(AActor* InteractingActor) override;

	/**
	 * Texte affiché quand le joueur vise le levier.
	 * @return Texte qui décrit l'action ou la raison pour laquelle le levier ne fera rien.
	 */
	virtual FText GetInteractionText_Implementation() const override;

	/**
	 * Le levier est actionnable à tout moment, sauf pendant son propre va-et-vient.
	 * @param InteractingActor  Pawn du joueur.
	 * @return false pendant l'animation.
	 */
	virtual bool CanInteract_Implementation(AActor* InteractingActor) const override;

	/**
	 * Avance le va-et-vient et sollicite l'ascenseur à la fin. Appelée par Tick et par les tests.
	 * @param DeltaSeconds  Durée à simuler, en secondes.
	 */
	void AdvanceLever(float DeltaSeconds);

	/**
	 * Indique si le va-et-vient est en cours.
	 * @return true pendant l'animation.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Elevator")
	bool IsAnimating() const { return bAnimating; }

	/** Déclenché par Interact au début du va-et-vient ; sert au son du levier dans le Blueprint. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Elevator")
	void OnLeverPulled();

	/**
	 * Déclenché par AdvanceLever à la fin du va-et-vient, une fois l'ascenseur sollicité (sons de retour).
	 * @param Action  Ce qui s'est passé.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Elevator")
	void OnLeverResolved(ESFElevatorLeverAction Action);

	/** Point d'arrêt de l'étage où le levier est posé. Obligatoire. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "SpellForge|Elevator")
	TObjectPtr<ASFElevatorStop> Stop;

	/** Ascenseur commandé. Laisser vide : l'ascenseur du niveau est trouvé tout seul. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "SpellForge|Elevator")
	TObjectPtr<ASFElevator> Elevator;

	/** Angle maximal du manche pendant le va-et-vient. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Elevator", meta = (Units = "deg"))
	float SwingAngle = 45.f;

	/** Durée totale de l'aller-retour. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Elevator", meta = (ClampMin = "0.05", Units = "s"))
	float SwingDuration = 0.6f;

	/** Texte quand l'ascenseur est ici. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Elevator|Text")
	FText DepartText;

	/** Texte quand l'ascenseur est arrêté ailleurs. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Elevator|Text")
	FText CallText;

	/** Texte quand l'ascenseur est occupé ailleurs. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Elevator|Text")
	FText QueueCallText;

	/** Texte quand l'ascenseur arrive. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Elevator|Text")
	FText ArrivingText;

	/** Texte quand l'appel est déjà en attente. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Elevator|Text")
	FText AlreadyQueuedText;

	/** Texte quand le levier ne peut pas fonctionner (étage verrouillé, niveau mal configuré). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Elevator|Text")
	FText UnavailableText;

protected:
	/** Socle fixe du levier. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Elevator")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	/** Pivot du manche : c'est lui qui tourne. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Elevator")
	TObjectPtr<USceneComponent> HandlePivot;

	/** Manche, choisi dans le Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Elevator")
	TObjectPtr<UStaticMeshComponent> HandleMesh;

private:
	/** Vrai pendant le va-et-vient. */
	bool bAnimating = false;

	/** Temps écoulé depuis le début du va-et-vient. */
	float SwingElapsed = 0.f;

	/** Rotation du pivot au repos, relevée au début du va-et-vient. */
	FQuat RestRotation = FQuat::Identity;
};
