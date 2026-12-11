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

	/** Utiliser (LMB) : coup de pioche si la main est libre d'objet. */
	void PrimaryUse();

	/** Appui sur prendre/interagir (RMB) : interagit ou saisit ; avec un objet en main, active la rotation. */
	void StartGrabInput();

	/** Relâchement de RMB : coupe la rotation ; un appui bref sans mouvement interagit sans lâcher l'objet. */
	void StopGrabInput();

	/** RMB interrompu (menu ouvert…) : coupe la rotation sans interagir. */
	void CancelGrabInput();

	/** Appui sur « lâcher » (A) : commence la charge si un objet est tenu. */
	void StartReleaseInput();

	/** Relâchement de A : lâche ou lance l'objet ; la main vide d'objet, lâche la pioche. */
	void StopReleaseInput();

	/** A interrompu : annule la charge sans rien lâcher. */
	void CancelReleaseInput();

	/**
	 * Met une pioche en main. Appelée par l'interaction avec la pioche.
	 * @param NewPickaxe  Pioche à équiper.
	 * @return true si elle est équipée (refus si une pioche est déjà tenue).
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Player")
	bool EquipPickaxe(ASFPickaxe* NewPickaxe);

	/** Lâche la pioche devant le personnage. Sans effet sans pioche. */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Player")
	void DropPickaxe();

	/**
	 * Pioche portée par le personnage.
	 * @return Pioche équipée, ou nul.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Player")
	ASFPickaxe* GetPickaxe() const;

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
	 * Déclenché quand la pioche portée change (EquipPickaxe, DropPickaxe). Pour la pose des bras.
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
	 * Handler de USFGrabComponent::OnObjectGrabbed : range la pioche.
	 * @param GrabbedActor  Objet saisi.
	 */
	UFUNCTION()
	void HandleObjectGrabbed(AActor* GrabbedActor);

	/**
	 * Handler de USFGrabComponent::OnObjectReleased : ressort la pioche et coupe la rotation.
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

	/** Pioche équipée. */
	UPROPERTY(Transient)
	TObjectPtr<ASFPickaxe> Pickaxe;

	/** Tremblement de charge en cours. */
	UPROPERTY(Transient)
	TObjectPtr<UCameraShakeBase> ActiveChargeShake;

	/** true tant que RMB tourne l'objet tenu. */
	bool bRotatingHeld = false;

	/** true si A a été enfoncé main vide d'objet, avec la pioche. */
	bool bPendingPickaxeDrop = false;

	/** Instant de l'appui sur RMB (temps du monde). */
	double RotateStartTime = 0.0;

	/** Mouvement de souris cumulé pendant l'appui sur RMB. */
	float RotateMouseTravel = 0.f;
};
