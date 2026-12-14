// SpellForge - composant de construction du joueur (sf-06).

#pragma once

#include "CoreMinimal.h"
#include "Building/SFBuildTypes.h"
#include "Components/ActorComponent.h"
#include "SFBuildComponent.generated.h"

class ASFBuildable;
class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UInputMappingContext;
class UMaterialInterface;
class UStaticMeshComponent;
struct FInputActionValue;

/**
 * Diffusé quand le mode de construction change.
 * Déclenché par USFBuildComponent::CycleBuildMode. Écouté par les Blueprints (son) et l'UI.
 * @param NewMode  Mode désormais actif.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSFOnBuildModeChangedSignature, ESFBuildMode, NewMode);

/**
 * Diffusé quand l'aperçu passe de valide à invalide ou l'inverse.
 * Déclenché par USFBuildComponent pendant le port d'un objet. Écouté par les Blueprints (son, réticule).
 * @param bValid  true si un appui bref sur « lâcher » posera l'objet.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSFOnPlacementValidityChangedSignature, bool, bValid);

/**
 * Pose l'objet de construction porté (GDD §11.2). Tant qu'un ASFBuildable est tenu, l'objet est remplacé par un aperçu :
 * un appui bref sur « lâcher » le pose dessus, un appui long le lance.
 * Molette : rotation (lacet ; Ctrl : tangage ; Alt : roulis). E : allumer ou éteindre la machine visée.
 * À ajouter au personnage dans l'éditeur ; il ne dépend d'aucune classe du joueur.
 */
UCLASS(ClassGroup = (SpellForge), meta = (BlueprintSpawnableComponent))
class SPELLFORGE_API USFBuildComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Constructeur : active le tick. */
	USFBuildComponent();

	/**
	 * Lie les entrées dès que le contrôleur existe et met à jour l'aperçu.
	 * @param DeltaTime         Durée de l'image.
	 * @param TickType          Type de tick.
	 * @param ThisTickFunction  Fonction de tick.
	 */
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * Retire l'aperçu et le contexte d'entrée de la construction.
	 * @param EndPlayReason  Raison de la fin de jeu.
	 */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Passe au mode suivant (touche B). Reste en mode libre tant que la grille n'est pas achetée. */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Building")
	void CycleBuildMode();

	/**
	 * Mode actif.
	 * @return Libre ou Grille.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Building")
	ESFBuildMode GetBuildMode() const { return BuildMode; }

	/**
	 * Indique si la grille est achetée.
	 * @return true si Upgrade.Build.Grid >= 1.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Building")
	bool IsGridUnlocked() const;

	/**
	 * Tourne l'objet à poser d'un pas (5° en libre, 30° sur grille). Sans effet si rien n'est porté.
	 * @param Axis       Lacet (Z), tangage (Y) ou roulis (X).
	 * @param Direction  +1 ou -1.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Building")
	void RotateStep(EAxis::Type Axis, int32 Direction);

	/** Allume ou éteint la machine visée (touche E). */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Building")
	void ToggleTargetActivation();

	/**
	 * Commence l'aperçu d'un objet saisi. Appelée par ASFBuildable::OnGrabbed.
	 * @param Buildable  Objet porté.
	 */
	void NotifyHeld(ASFBuildable* Buildable);

	/**
	 * Termine l'aperçu : pose l'objet (vitesse nulle et aperçu valide), sinon le remet devant la vue.
	 * Appelée par ASFBuildable::OnGrabReleased.
	 * @param Buildable   Objet relâché.
	 * @param Velocity    Vitesse transmise par le joueur.
	 * @param bWasHidden  true si l'aperçu avait remplacé l'objet.
	 */
	void NotifyReleased(ASFBuildable* Buildable, const FVector& Velocity, bool bWasHidden);

	/**
	 * Indique si l'aperçu actuel peut être posé.
	 * @return true si valide.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Building")
	bool IsPlacementValid() const { return bPlacementValid; }

	/** Diffusé au changement de mode (voir FSFOnBuildModeChangedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Building")
	FSFOnBuildModeChangedSignature OnBuildModeChanged;

	/** Diffusé quand la validité de l'aperçu change (voir FSFOnPlacementValidityChangedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Building")
	FSFOnPlacementValidityChangedSignature OnPlacementValidityChanged;

	/** Espace entre le joueur et le bord de l'objet en mode libre (GDD §11.2 : 0,5 m). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Building|Free", meta = (ClampMin = "0", Units = "cm"))
	float FreeDistance = 50.f;

	/** Pas de rotation en mode libre. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Building|Free", meta = (ClampMin = "1", Units = "deg"))
	float FreeRotationStep = 5.f;

	/** true : en mode libre aussi, un chevauchement interdit la pose. */
	// TODO-DESIGN : valeur provisoire (GDD §11.2 : collisions du mode libre à définir)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Building|Free")
	bool bFreeModeBlocksOverlap = true;

	/** Taille d'une case de la grille (GDD §11.2 : 1 m). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Building|Grid", meta = (ClampMin = "1", Units = "cm"))
	float GridCellSize = 100.f;

	/** Pas de rotation sur grille. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Building|Grid", meta = (ClampMin = "1", Units = "deg"))
	float GridRotationStep = 30.f;

	/** Pas auquel le cap de la vue est arrondi pour orienter l'objet sur la grille. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Building|Grid", meta = (ClampMin = "1", Units = "deg"))
	float GridViewAlignmentStep = 90.f;

	/** Portée de visée en mode grille. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Building|Grid", meta = (ClampMin = "0", Units = "cm"))
	float GridPlacementRange = 500.f;

	/** Portée de la touche E. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Building", meta = (ClampMin = "0", Units = "cm"))
	float ActivationRange = 300.f;

	/** Recouvrement toléré avant qu'une pose soit refusée. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Building", meta = (ClampMin = "0", Units = "cm"))
	float OverlapTolerance = 2.f;

	/** Matériau de l'aperçu posable ; vide : matériaux de l'objet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Building|Preview")
	TObjectPtr<UMaterialInterface> ValidPreviewMaterial;

	/** Matériau de l'aperçu refusé ; vide : matériaux de l'objet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Building|Preview")
	TObjectPtr<UMaterialInterface> InvalidPreviewMaterial;

private:
	/** Position d'aperçu calculée. */
	struct FPlacement
	{
		/** Position de l'acteur. */
		FVector Location = FVector::ZeroVector;
		/** Orientation de l'acteur. */
		FQuat Rotation = FQuat::Identity;
		/** true si la pose est permise. */
		bool bValid = false;
	};

	/** Crée le contexte d'entrée (molette, E) et lie les actions au contrôleur du porteur. */
	void TryBindInput();

	/**
	 * Handler de la molette : Ctrl tourne en tangage, Alt en roulis, sinon en lacet.
	 * @param Value  Cran de molette.
	 */
	void HandleRotateInput(const FInputActionValue& Value);

	/**
	 * Point de vue du porteur.
	 * @param OutLocation  Position de l'œil.
	 * @param OutRotation  Orientation de la vue.
	 */
	void GetView(FVector& OutLocation, FRotator& OutRotation) const;

	/**
	 * Trace depuis la vue, en ignorant le porteur et l'objet tenu.
	 * @param Distance  Portée en cm.
	 * @param OutHit    Résultat.
	 * @return true si quelque chose est touché.
	 */
	bool TraceView(float Distance, FHitResult& OutHit) const;

	/**
	 * Placement libre : devant le joueur, ou contre la surface visée si elle est plus proche.
	 * @param Buildable  Objet à poser.
	 * @return Placement calculé.
	 */
	FPlacement ComputeFreePlacement(const ASFBuildable& Buildable) const;

	/**
	 * Placement sur grille : contre la face d'un objet posé (accroche) ou sur les cases du monde.
	 * @param Buildable     Objet à poser.
	 * @param OutPlacement  Placement calculé.
	 * @return false si aucune surface n'est visée.
	 */
	bool ComputeGridPlacement(const ASFBuildable& Buildable, FPlacement& OutPlacement) const;

	/**
	 * Indique si l'emplacement est libre : ni corps bloquant, ni pion.
	 * @param Buildable   Objet à poser.
	 * @param Placement   Emplacement testé.
	 * @param bCheckBody  false pour ne tester que les pions.
	 * @return true si libre.
	 */
	bool IsSpaceFree(const ASFBuildable& Buildable, const FPlacement& Placement, bool bCheckBody) const;

	/** Recalcule le placement de l'objet tenu et déplace l'aperçu. */
	void UpdatePreview();

	/**
	 * Crée les meshes d'aperçu à partir de ceux de l'objet.
	 * @param Buildable  Objet porté.
	 */
	void CreatePreview(const ASFBuildable& Buildable);

	/** Détruit les meshes d'aperçu. */
	void ClearPreview();

	/**
	 * Change la validité et diffuse OnPlacementValidityChanged.
	 * @param bValid  Nouvelle validité.
	 */
	void SetPlacementValid(bool bValid);

	/**
	 * Remet devant la vue, du bon côté des murs, un objet déplacé sans collision pendant qu'il était masqué.
	 * @param Buildable  Objet à replacer.
	 */
	void MoveToSafeDrop(ASFBuildable& Buildable) const;

	/** Meshes d'aperçu. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> PreviewMeshes;

	/** Transform de chaque mesh d'aperçu relatif à l'acteur. */
	TArray<FTransform> PreviewOffsets;

	/** Contexte d'entrée de la construction. */
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> BuildMappingContext;

	/** Action de rotation (molette). */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> RotateAction;

	/** Action d'activation (E). */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ActivateAction;

	/** Sous-système auquel le contexte d'entrée a été ajouté, pour l'en retirer. */
	TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> InputSubsystem;

	/** Objet porté. */
	TWeakObjectPtr<ASFBuildable> HeldBuildable;

	/** Dernier placement calculé. */
	FPlacement CurrentPlacement;

	/** Rotation choisie à la molette. */
	FRotator RotationOffset = FRotator::ZeroRotator;

	/** Mode actif. */
	ESFBuildMode BuildMode = ESFBuildMode::Free;

	/** Validité de l'aperçu. */
	bool bPlacementValid = false;
};
