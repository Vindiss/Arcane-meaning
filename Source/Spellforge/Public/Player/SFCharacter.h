// SpellForge - personnage joueur à la première personne (sf-02).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SFCharacter.generated.h"

class ASFPickaxe;
class UCameraComponent;
class UCameraShakeBase;
class USFGrabComponent;
class USFInteractionComponent;

/**
 * Parent C++ du personnage jouable. Reçoit les intentions du contrôleur (ASFPlayerController) et les répartit
 * entre le déplacement, la prise d'objets, l'interaction et la pioche.
 * La caméra et les bras sont fournis par le Blueprint enfant.
 */
UCLASS()
class SPELLFORGE_API ASFCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	/** Constructeur : crée les composants de prise et d'interaction. */
	ASFCharacter();

	/** Abonne le personnage aux événements de prise. */
	virtual void PostInitializeComponents() override;

	/** Applique la vitesse de marche. */
	virtual void BeginPlay() override;

	/**
	 * Met à jour le tremblement de caméra pendant la charge d'un lancer.
	 * @param DeltaSeconds  Durée de l'image.
	 */
	virtual void Tick(float DeltaSeconds) override;

	/**
	 * Déplacement relatif à l'orientation du personnage.
	 * @param Value  X = droite, Y = avant.
	 */
	void MoveInput(const FVector2D& Value);

	/**
	 * Mouvement de souris : tourne l'objet tenu si la rotation est active, sinon la caméra.
	 * @param Value  Déplacement de la souris, sensibilité déjà appliquée.
	 */
	void LookInput(const FVector2D& Value);

	/**
	 * Active ou coupe le sprint.
	 * @param bSprinting  true tant que la touche est enfoncée.
	 */
	void SetSprinting(bool bSprinting);

	/** Utiliser (LMB) : coup de pioche si la pioche est en main. */
	void PrimaryUse();

	/**
	 * Appui sur prendre/interagir (RMB) : interagit, sinon saisit si la main est vide.
	 * Avec un objet porté, active la rotation ; avec la pioche, permet seulement d'interagir.
	 */
	void StartGrabInput();

	/** Relâchement de RMB : coupe la rotation ; un appui bref sans mouvement interagit sans lâcher l'objet. */
	void StopGrabInput();

	/** RMB interrompu (menu ouvert…) : coupe la rotation sans interagir. */
	void CancelGrabInput();

	/** Appui sur « lâcher » (A) : commence l'appui sur l'objet ou la pioche tenue. */
	void StartReleaseInput();

	/** Relâchement de A : lâche ou lance l'objet ; la pioche est seulement lâchée. */
	void StopReleaseInput();

	/** A interrompu : annule la charge sans rien lâcher. */
	void CancelReleaseInput();

	/**
	 * Pioche tenue en main.
	 * @return Pioche portée, ou nul.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Player")
	ASFPickaxe* GetPickaxe() const;

	/**
	 * Point où attacher un outil : la main des bras à la première personne, sinon la caméra.
	 * @param OutSocketName  Socket de la main, ou NAME_None pour une attache sans socket.
	 * @return Composant porteur (jamais nul pour un personnage complet).
	 */
	USceneComponent* FindToolAttachment(FName& OutSocketName) const;

	/**
	 * Indique si la souris tourne actuellement l'objet tenu.
	 * @return true pendant la rotation.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Player")
	bool IsRotatingHeldObject() const { return bRotatingHeld; }

	/**
	 * Caméra fournie par le Blueprint.
	 * @return Première caméra du personnage, ou nul.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Player")
	UCameraComponent* GetViewCamera() const;

	/**
	 * Composant de prise d'objets.
	 * @return Composant SFGrab.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Player")
	USFGrabComponent* GetGrabComponent() const { return GrabComponent; }

	/**
	 * Composant d'interaction.
	 * @return Composant SFInteraction.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Player")
	USFInteractionComponent* GetInteractionComponent() const { return InteractionComponent; }

	/**
	 * Déclenché quand la pioche est prise ou lâchée (HandleObjectGrabbed, HandleObjectReleased). Pour la pose des bras.
	 * @param NewPickaxe  Pioche portée, ou nul.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Player")
	void OnPickaxeChanged(ASFPickaxe* NewPickaxe);

	/** Vitesse de marche en cm/s. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Movement", meta = (ClampMin = "0"))
	float NormalWalkSpeed = 400.f;

	/** Vitesse de sprint en cm/s. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Movement", meta = (ClampMin = "0"))
	float SprintingWalkSpeed = 650.f;

	/** Durée maximale d'un appui bref sur RMB qui interagit avec un objet en main. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Interaction", meta = (ClampMin = "0", Units = "s"))
	float InteractTapDuration = 0.2f;

	/** Mouvement de souris maximal toléré pendant cet appui bref. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Interaction", meta = (ClampMin = "0"))
	float InteractTapMaxMouseTravel = 2.f;

	/** Nom du composant du Blueprint qui porte la pioche (bras à la première personne). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Pickaxe")
	FName ToolAttachComponentName = TEXT("FirstPersonMesh");

	/** Socket de la main sur ce composant ; absent, la pioche est attachée à la caméra. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Pickaxe")
	FName ToolSocketName = TEXT("HandGrip_R");

	/** Tremblement de caméra joué pendant la charge d'un lancer (ex. BPCS_ThrowCharge). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Throw")
	TSubclassOf<UCameraShakeBase> ChargeShakeClass;

	/** Intensité du tremblement au début de la charge. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Throw", meta = (ClampMin = "0"))
	float ChargeShakeMinScale = 0.3f;

	/** Intensité du tremblement à charge maximale. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Throw", meta = (ClampMin = "0"))
	float ChargeShakeMaxScale = 1.f;

private:
	/**
	 * Handler de USFGrabComponent::OnObjectGrabbed : signale la prise de la pioche.
	 * @param GrabbedActor  Objet saisi.
	 */
	UFUNCTION()
	void HandleObjectGrabbed(AActor* GrabbedActor);

	/**
	 * Handler de USFGrabComponent::OnObjectReleased : coupe la rotation et signale le lâcher de la pioche.
	 * @param ReleasedActor  Objet relâché.
	 * @param Velocity       Vitesse transmise.
	 */
	UFUNCTION()
	void HandleObjectReleased(AActor* ReleasedActor, FVector Velocity);

	/** Démarre, ajuste ou arrête le tremblement de caméra selon la charge. */
	void UpdateChargeShake();

	/** Prise, rotation et lancer. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USFGrabComponent> GrabComponent;

	/** Interaction avec la cible visée. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USFInteractionComponent> InteractionComponent;

	/** Tremblement de charge en cours. */
	UPROPERTY(Transient)
	TObjectPtr<UCameraShakeBase> ActiveChargeShake;

	/** true tant que RMB tourne l'objet tenu. */
	bool bRotatingHeld = false;

	/** true tant que la pioche est en main, pour signaler son lâcher même si elle a été détruite. */
	bool bHoldingPickaxe = false;

	/** Instant de l'appui sur RMB (temps du monde). */
	double RotateStartTime = 0.0;

	/** Mouvement de souris cumulé pendant l'appui sur RMB. */
	float RotateMouseTravel = 0.f;
};
