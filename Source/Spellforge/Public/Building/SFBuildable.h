// SpellForge - base des objets de construction (sf-06).

#pragma once

#include "CoreMinimal.h"
#include "Core/SFGrabbable.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "SFBuildable.generated.h"

class UStaticMeshComponent;

/**
 * Diffusé quand l'objet vient d'être posé par le joueur sur son aperçu.
 * Déclenché par ASFBuildable::PlaceAt. Écouté par les Blueprints (son, VFX).
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSFOnBuildablePlacedSignature);

/**
 * Diffusé quand l'objet se fige ou se libère.
 * Déclenché par ASFBuildable::Stabilize et Unstabilize. Écouté par les Blueprints (son, VFX).
 * @param bStabilized  true si l'objet vient de se figer.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSFOnStabilizedChangedSignature, bool, bStabilized);

/**
 * Objet de construction : corps physique saisissable, posé par USFBuildComponent.
 * Avec Upgrade.Build.Stabilization, il se fige au premier contact et reste saisissable (GDD §11.3).
 * Le mesh racine porte la physique ; son encombrement sert au placement.
 */
UCLASS(Abstract, Blueprintable)
class SPELLFORGE_API ASFBuildable : public AActor, public ISFGrabbable
{
	GENERATED_BODY()

public:
	/** Constructeur : crée le mesh physique au profil SF_Grabbable. */
	ASFBuildable();

	/**
	 * Applique la masse réglée.
	 * @param Transform  Transform de construction.
	 */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** S'abonne aux contacts et aux améliorations. */
	virtual void BeginPlay() override;

	/**
	 * Se désabonne des améliorations.
	 * @param EndPlayReason  Raison de la fin de jeu.
	 */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/**
	 * Saisissable tant qu'il n'est pas déjà tenu, figé ou non.
	 * @return true si le joueur peut le prendre.
	 */
	virtual bool CanBeGrabbed_Implementation() const override;

	/**
	 * Libère l'objet s'il était figé et prévient le composant de construction du porteur. Déclenché par le joueur.
	 * @param Grabber  Acteur qui le saisit.
	 */
	virtual void OnGrabbed_Implementation(AActor* Grabber) override;

	/**
	 * Rétablit collision et visibilité, puis laisse le composant de construction poser l'objet. Déclenché par le joueur.
	 * @param Velocity  Vitesse transmise ; zéro pour une pose.
	 */
	virtual void OnGrabReleased_Implementation(FVector Velocity) override;

	/**
	 * Pose l'objet, immobile, à la position de l'aperçu et diffuse OnPlaced.
	 * @param Location  Position de l'acteur.
	 * @param Rotation  Orientation de l'acteur.
	 */
	void PlaceAt(const FVector& Location, const FQuat& Rotation);

	/** Fige l'objet (physique coupée). Sans effet s'il est tenu ou déjà figé. */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Building")
	void Stabilize();

	/** Rend l'objet à la physique. Sans effet s'il n'est pas figé. */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Building")
	void Unstabilize();

	/**
	 * Masque l'objet tenu et coupe ses collisions pendant que l'aperçu le remplace, ou le rétablit.
	 * @param bHide  true pour masquer.
	 */
	void SetPreviewHidden(bool bHide);

	/**
	 * Encombrement du mesh racine, à l'échelle de l'acteur.
	 * @param OutCenter  Centre relatif au pivot, dans le repère de l'acteur.
	 * @param OutExtent  Demi-dimensions (cm).
	 */
	void GetPlacementBox(FVector& OutCenter, FVector& OutExtent) const;

	/**
	 * Indique si le joueur peut allumer ou éteindre l'objet (touche E).
	 * @return true pour une machine activable.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Building")
	virtual bool CanToggleActivation() const { return false; }

	/** Allume ou éteint l'objet. Appelée par USFBuildComponent (touche E). Sans effet par défaut. */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Building")
	virtual void ToggleActivation() {}

	/**
	 * Indique si l'objet est porté par le joueur.
	 * @return true entre la prise et le relâchement.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Building")
	bool IsHeld() const { return bHeld; }

	/**
	 * Indique si l'objet est figé.
	 * @return true si stabilisé.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Building")
	bool IsStabilized() const { return bStabilized; }

	/**
	 * Indique si l'objet arrête le vent des Pierres de vent (et n'est pas poussé par lui).
	 * @return true pour une plaque.
	 */
	bool BlocksWind() const { return bBlocksWind; }

	/**
	 * Mesh racine.
	 * @return Mesh physique.
	 */
	UStaticMeshComponent* GetMesh() const { return Mesh; }

	/** Diffusé à chaque pose (voir FSFOnBuildablePlacedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Building")
	FSFOnBuildablePlacedSignature OnPlaced;

	/** Diffusé quand l'objet se fige ou se libère (voir FSFOnStabilizedChangedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Building")
	FSFOnStabilizedChangedSignature OnStabilizedChanged;

protected:
	/**
	 * Masse appliquée au corps physique.
	 * @return Masse en kg.
	 */
	virtual float GetDesiredMass() const { return MassKg; }

	/** Appelée après chaque prise ou relâchement, pour les machines qui s'arrêtent quand on les porte. */
	virtual void OnHeldStateChanged() {}

	/** Masse de l'objet. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Building", meta = (ClampMin = "0.1", Units = "kg"))
	float MassKg = 15.f;

	/** true : l'objet arrête le vent. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Building")
	bool bBlocksWind = false;

	/** Vitesse sous laquelle un objet déjà posé se fige à l'achat de la stabilisation. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Building", meta = (ClampMin = "0"))
	float RestingSpeed = 5.f;

private:
	/**
	 * Handler de contact physique (Mesh->OnComponentHit) : fige l'objet si l'amélioration est achetée.
	 * Les contacts avec un pion sont ignorés.
	 * @param HitComponent   Mesh de cet objet.
	 * @param OtherActor     Acteur touché.
	 * @param OtherComp      Composant touché.
	 * @param NormalImpulse  Impulsion du choc.
	 * @param Hit            Détail du contact.
	 */
	UFUNCTION()
	void HandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	/**
	 * Handler de USFProgressionSubsystem::OnUpgradeChanged : fige les objets déjà au repos à l'achat.
	 * @param UpgradeTag  Amélioration modifiée.
	 * @param NewLevel    Nouveau niveau.
	 */
	UFUNCTION()
	void HandleUpgradeChanged(FGameplayTag UpgradeTag, int32 NewLevel);

	/**
	 * Indique si la stabilisation est achetée.
	 * @return true si Upgrade.Build.Stabilization >= 1.
	 */
	bool HasStabilizationUpgrade() const;

	/** Mesh physique, racine de l'acteur. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Porteur actuel. */
	TWeakObjectPtr<AActor> Holder;

	/** Réponses de collision d'avant la prise. */
	FCollisionResponseContainer SavedResponses;

	/** true entre la prise et le relâchement. */
	bool bHeld = false;

	/** true quand l'objet est figé. */
	bool bStabilized = false;

	/** true tant que l'aperçu remplace l'objet tenu. */
	bool bPreviewHidden = false;
};
