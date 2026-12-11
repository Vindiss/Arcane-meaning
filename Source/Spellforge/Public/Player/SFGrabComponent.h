// SpellForge - prise, rotation et lancer d'objets (sf-02).

#pragma once

#include "CoreMinimal.h"
#include "PhysicsEngine/PhysicsHandleComponent.h"
#include "SFGrabComponent.generated.h"

/**
 * Diffusé quand un objet vient d'être saisi.
 * Déclenché par USFGrabComponent::TryGrab. Écouté par le personnage (rangement de la pioche) et les Blueprints (son).
 * @param GrabbedActor  Objet désormais tenu.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSFOnObjectGrabbedSignature, AActor*, GrabbedActor);

/**
 * Diffusé quand l'objet tenu quitte la main : lâcher, lancer, rupture de la prise ou destruction.
 * Déclenché par USFGrabComponent. Écouté par le personnage et les Blueprints (son de lancer).
 * @param ReleasedActor  Objet relâché ; nul s'il a été détruit.
 * @param Velocity       Vitesse transmise (cm/s), zéro pour un simple lâcher.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSFOnObjectReleasedSignature, AActor*, ReleasedActor, FVector, Velocity);

/**
 * Diffusé quand l'appui sur « lâcher » dépasse la durée d'un appui bref : la charge du lancer commence.
 * Déclenché par USFGrabComponent::AdvanceThrowCharge. Écouté par les Blueprints (son de charge).
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSFOnThrowChargeStartedSignature);

/**
 * Tient l'unique objet ISFGrabbable du joueur. Un objet ordinaire est porté devant la vue par le PhysicsHandle,
 * tourné et lancé ; la puissance de lancer dépend de Upgrade.Throw.Power et de la masse de l'objet.
 * La pioche (ASFPickaxe) est un outil : elle s'attache elle-même à la main, sans PhysicsHandle, rotation ni lancer.
 */
UCLASS(ClassGroup = (SpellForge), meta = (BlueprintSpawnableComponent))
class SPELLFORGE_API USFGrabComponent : public UPhysicsHandleComponent
{
	GENERATED_BODY()

public:
	/** Constructeur : fixe les valeurs par défaut et active le tick. */
	USFGrabComponent();

	/**
	 * Met à jour la charge du lancer et la cible du PhysicsHandle, et rompt la prise si l'objet n'est plus tenable.
	 * @param DeltaTime         Durée de l'image.
	 * @param TickType          Type de tick.
	 * @param ThisTickFunction  Fonction de tick.
	 */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * Saisit l'objet visé si la main est vide, s'il implémente ISFGrabbable et l'accepte (CanBeGrabbed).
	 * Hors outil, il doit aussi posséder un corps physique simulé.
	 * @param HitComponent  Composant touché par la trace.
	 * @return true si l'objet est désormais tenu.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Grab")
	bool TryGrab(UPrimitiveComponent* HitComponent);

	/** Lâche l'objet ou l'outil tenu sans vitesse. Sans effet si la main est vide. */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Grab")
	void DropObject();

	/**
	 * Lance l'objet tenu droit devant la vue. Un outil est seulement lâché.
	 * @param ChargeRatio  Charge du lancer, de 0 (minimale) à 1 (maximale).
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Grab")
	void ThrowObject(float ChargeRatio);

	/** Début de l'appui sur « lâcher » : un appui bref lâchera, un appui long chargera un lancer (sauf avec un outil). */
	void StartThrowCharge();

	/**
	 * Fait avancer la durée de l'appui sur « lâcher ». Appelée à chaque tick.
	 * @param DeltaTime  Durée écoulée en secondes.
	 */
	void AdvanceThrowCharge(float DeltaTime);

	/** Fin de l'appui sur « lâcher » : lâche (appui bref) ou lance avec la charge accumulée. */
	void FinishThrowCharge();

	/** Annule l'appui en cours sans lâcher l'objet (entrée interrompue). */
	void CancelThrowCharge();

	/**
	 * Fait tourner l'objet tenu autour des axes de la vue.
	 * @param Delta  Déplacement de la souris (X = horizontal, Y = vertical), sensibilité déjà appliquée.
	 */
	void AddRotationInput(const FVector2D& Delta);

	/**
	 * Indique si un objet est tenu.
	 * @return true si la main porte un objet.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Grab")
	bool IsCarryingObject() const;

	/**
	 * Indique si l'objet tenu est un outil en main (pioche).
	 * @return true avec un outil.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Grab")
	bool IsCarryingTool() const;

	/**
	 * Objet actuellement tenu.
	 * @return Acteur tenu, ou nul.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Grab")
	AActor* GetHeldActor() const;

	/**
	 * Indique si un lancer est en cours de charge (appui plus long qu'un appui bref).
	 * @return true pendant la charge.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Grab")
	bool IsChargingThrow() const;

	/**
	 * Charge actuelle du lancer.
	 * @return Valeur de 0 à 1 ; 0 hors charge.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Grab")
	float GetThrowChargeRatio() const;

	/**
	 * Calcule la vitesse d'un lancer.
	 * @param ChargeRatio   Charge de 0 à 1.
	 * @param UpgradeLevel  Niveau de Upgrade.Throw.Power.
	 * @param Mass          Masse de l'objet en kg.
	 * @return Vitesse en cm/s.
	 */
	float ComputeThrowSpeed(float ChargeRatio, int32 UpgradeLevel, float Mass) const;

	/** Diffusé à chaque prise (voir FSFOnObjectGrabbedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Grab")
	FSFOnObjectGrabbedSignature OnObjectGrabbed;

	/** Diffusé à chaque relâchement (voir FSFOnObjectReleasedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Grab")
	FSFOnObjectReleasedSignature OnObjectReleased;

	/** Diffusé au début de la charge (voir FSFOnThrowChargeStartedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Grab")
	FSFOnThrowChargeStartedSignature OnThrowChargeStarted;

	/** Distance entre la vue et l'objet tenu, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Grab", meta = (ClampMin = "50", Units = "cm"))
	float HoldDistance = 200.f;

	/** Espace minimal entre la vue et la surface d'un gros objet, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Grab", meta = (ClampMin = "0", Units = "cm"))
	float HeldSurfaceClearance = 80.f;

	/** Écart au point de maintien au-delà duquel la prise peut se rompre (objet coincé), en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Grab", meta = (ClampMin = "100", Units = "cm"))
	float BreakDistance = 350.f;

	/** Durée pendant laquelle l'écart doit être dépassé avant la rupture. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Grab", meta = (ClampMin = "0", Units = "s"))
	float BreakDelay = 0.4f;

	/** Rotation de l'objet tenu, en degrés par unité de souris. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Grab", meta = (ClampMin = "0"))
	float RotationDegreesPerInput = 2.f;

	/** Durée maximale d'un appui bref : en dessous, l'objet est lâché et non lancé. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Throw", meta = (ClampMin = "0", Units = "s"))
	float TapDuration = 0.2f;

	/** Durée de charge pour atteindre la puissance maximale, après l'appui bref. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Throw", meta = (ClampMin = "0.05", Units = "s"))
	float FullChargeDuration = 1.f;

	/** Vitesse d'un lancer sans charge, en cm/s. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Throw", meta = (ClampMin = "0"))
	float MinThrowSpeed = 600.f;

	/** Vitesse d'un lancer à charge maximale, en cm/s. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Throw", meta = (ClampMin = "0"))
	float MaxThrowSpeed = 1800.f;

	/** Multiplicateur de vitesse selon le niveau de Upgrade.Throw.Power (index = niveau). */
	// TODO-DESIGN : valeur provisoire (docs/balancing/propositions-demo.md)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Throw")
	TArray<float> ThrowPowerByUpgradeLevel = { 1.f, 1.35f, 1.7f };

	/** Masse jusqu'à laquelle le poids ne ralentit pas le lancer, en kg. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Throw", meta = (ClampMin = "0.01", Units = "kg"))
	float ReferenceMass = 1.f;

	/** Influence de la masse au-delà de la référence (0 = aucune, 1 = vitesse inversement proportionnelle). */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Throw", meta = (ClampMin = "0", ClampMax = "1"))
	float MassInfluence = 0.25f;

private:
	/**
	 * Retire l'objet de la main, applique la vitesse, rétablit la collision et prévient l'objet et les écouteurs.
	 * @param Velocity  Vitesse à transmettre (cm/s).
	 */
	void ReleaseHeld(const FVector& Velocity);

	/**
	 * Calcule le point de maintien et l'orientation voulue de l'objet.
	 * @param OutLocation  Position cible.
	 * @param OutRotation  Orientation cible.
	 * @return false si le propriétaire n'est pas un pion.
	 */
	bool ComputeTarget(FVector& OutLocation, FRotator& OutRotation) const;

	/** Acteur tenu. */
	UPROPERTY(Transient)
	TObjectPtr<AActor> HeldActor;

	/** Composant tenu. */
	UPROPERTY(Transient)
	TObjectPtr<UPrimitiveComponent> HeldComponent;

	/**
	 * true entre la prise et le relâchement. Reste vrai si le ramasse-miettes annule les pointeurs d'un objet détruit,
	 * pour que le relâchement soit tout de même signalé.
	 */
	bool bHolding = false;

	/** true si l'objet tenu est un outil, attaché à la main et non porté par le PhysicsHandle. */
	bool bHeldAsTool = false;

	/** Orientation de l'objet relative à la vue. */
	FQuat HeldRelativeRotation = FQuat::Identity;

	/** Réponse d'origine du composant tenu au canal Pawn. */
	ECollisionResponse PreviousPawnResponse = ECR_Block;

	/** Temps passé trop loin du point de maintien. */
	float BreakTimer = 0.f;

	/** Durée de l'appui en cours sur « lâcher ». */
	float ReleaseHoldTime = 0.f;

	/** true tant que « lâcher » est enfoncé avec un objet en main. */
	bool bReleaseHeldDown = false;
};
