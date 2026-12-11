// SpellForge - interaction avec les objets visés (sf-02).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "SFInteractionComponent.generated.h"

/**
 * Diffusé quand la cible d'interaction visée, son texte ou sa disponibilité change.
 * Déclenché par USFInteractionComponent::UpdateFocus (à chaque tick du composant). Écouté par l'UI (sf-08).
 * @param Target        Acteur ou composant ISFInteractable visé ; nul quand plus rien n'est visé.
 * @param Text          Texte de l'action proposée.
 * @param bCanInteract  true si l'interaction est possible maintenant.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FSFOnInteractionFocusChangedSignature, UObject*, Target, FText, Text, bool, bCanInteract);

/** Trace depuis la vue du joueur et appelle ISFInteractable (levier d'ascenseur, boutique, machines, outils). */
UCLASS(ClassGroup = (SpellForge), meta = (BlueprintSpawnableComponent))
class SPELLFORGE_API USFInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Constructeur : active un tick espacé pour la mise à jour de la cible visée. */
	USFInteractionComponent();

	/**
	 * Met à jour la cible visée.
	 * @param DeltaTime         Durée écoulée.
	 * @param TickType          Type de tick.
	 * @param ThisTickFunction  Fonction de tick.
	 */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * Trace droit devant la vue, en ignorant le joueur et l'objet qu'il tient.
	 * @param OutHit  Résultat de la trace.
	 * @return true si quelque chose est à portée.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Interaction")
	bool TraceTarget(FHitResult& OutHit) const;

	/**
	 * Interagit avec la cible visée, si elle l'accepte.
	 * @return true si Interact a été appelée.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Interaction")
	bool TryInteract();

	/**
	 * Interagit avec la cible d'un résultat de trace, après vérification de CanInteract.
	 * @param Hit  Résultat de trace.
	 * @return true si Interact a été appelée.
	 */
	bool InteractWithHit(const FHitResult& Hit);

	/**
	 * Cherche l'implémentation de ISFInteractable touchée : l'acteur d'abord, sinon le composant.
	 * @param Hit  Résultat de trace.
	 * @return Objet interactif, ou nul.
	 */
	static UObject* FindInteractable(const FHitResult& Hit);

	/** Diffusé quand la cible visée change (voir FSFOnInteractionFocusChangedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Interaction")
	FSFOnInteractionFocusChangedSignature OnFocusChanged;

	/** Portée de l'interaction et de la prise d'objets, en cm. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Interaction", meta = (ClampMin = "0", Units = "cm"))
	float InteractionRange = 300.f;

	/** Canal de la trace d'interaction. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Interaction")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

private:
	/** Recalcule la cible visée et diffuse OnFocusChanged si elle a changé. */
	void UpdateFocus();

	/** Dernière cible diffusée. */
	TWeakObjectPtr<UObject> FocusedTarget;

	/** Dernier texte diffusé. */
	FText FocusedText;

	/** Dernière disponibilité diffusée. */
	bool bFocusedCanInteract = false;

	/** true si la dernière diffusion portait sur une cible (permet de signaler sa destruction). */
	bool bHasFocus = false;
};
