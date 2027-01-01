// Personnage à la première personne (ancienne logique de BP_FirstPersonCharacter).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameplayTagContainer.h"
#include "SFInteractable.h"
#include "SFTypes.h"
#include "Engine/HitResult.h"
#include "Templates/SubclassOf.h"
#include "SFCharacter.generated.h"

class AActor;
class UMaterialInterface;
class UPrimitiveComponent;
class USceneComponent;
class USoundBase;
class UStaticMeshComponent;

class ASFBuildBase;
class ASFItemBase;
class ASFMagicShop;
class UCameraComponent;
class UCameraShakeBase;
class UInputAction;
class UInputComponent;
class UPhysicsHandleComponent;
class UUserWidget;
struct FInputActionValue;

UCLASS()
class SPELLFORGE_API ASFCharacter : public ACharacter, public ISFInteractable
{
	GENERATED_BODY()

public:
	/** Active le Tick. */
	ASFCharacter(const FObjectInitializer& ObjectInitializer);

	// --- Commandes ---

	/** Action : regarder (manette). */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	/** Action : regarder (souris). */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> MouseLookAction;

	/** Action : se déplacer. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	/** Action : sauter. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	/** Action : clic gauche. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> LeftClickAction;

	/** Action : clic droit. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> RightClickAction;

	/** Action : équiper (E). */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> EquipAction;

	/** Action : courir. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> SprintAction;

	/** Action : allumer / éteindre une construction. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> ActivateBuildAction;

	/** Action : mode construction précise. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> PrecisionBuildAction;

	/** Action : annuler la sélection. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> ReleaseAction;

	/** Action : tourner la construction. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputAction> RotateModeAction;

	// --- Réglages ---

	/** Vitesse de course. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float SprintSpeed = 750.f;

	/** Vitesse de marche. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float WalkSpeed = 300.f;

	/** Force du saut. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float JumpForce = 600.f;

	/** Vitesse de rotation (non utilisée par le Blueprint d'origine). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float RotateSpeed = 2.5f;

	/** Force de lancer maximale. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw")
	float MaxThrowForce = 3000.f;

	/** Force de lancer minimale. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw")
	float MinThrowForce = 200.f;

	/** Durée de charge maximale. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw")
	float MaxHoldReleasedTime = 3.f;

	/** Durée en dessous de laquelle E est un simple appui. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Throw")
	float ThrowTapTime = 0.25f;

	/** Sensibilité de rotation horizontale de l'objet tenu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float RotateYawSpeed = 0.4f;

	/** Sensibilité de rotation verticale de l'objet tenu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float RotatePitchSpeed = 0.4f;

	/** Pas de molette (non utilisé par le Blueprint d'origine). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float RotateWheelStep = 15.f;

	/** Multiplicateur de sensibilité réglé à la molette. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float RotateSensMul = 1.f;

	/** Distance à laquelle l'objet est porté. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Grab")
	float HoldDistance = 200.f;

	/** Distance entre deux bruits de pas. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	float StepStride = 190.f;

	// --- Assets ---

	/** Interface de jeu. */
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> HUDWidgetClass;

	/** Menu pause. */
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> PauseMenuWidgetClass;

	/** Boutique. */
	UPROPERTY(EditAnywhere, Category = "UI")
	TSubclassOf<UUserWidget> ShopWidgetClass;

	/** Tremblement de caméra pendant la charge. */
	UPROPERTY(EditAnywhere, Category = "Throw")
	TSubclassOf<UCameraShakeBase> ThrowChargeShake;

	/** Son de ramassage. */
	UPROPERTY(EditAnywhere, Category = "Audio")
	TObjectPtr<USoundBase> PickupSound;

	/** Son d'équipement. */
	UPROPERTY(EditAnywhere, Category = "Audio")
	TObjectPtr<USoundBase> EquipSound;

	/** Son de charge. */
	UPROPERTY(EditAnywhere, Category = "Audio")
	TObjectPtr<USoundBase> ChargeTickSound;

	/** Son de lancer. */
	UPROPERTY(EditAnywhere, Category = "Audio")
	TObjectPtr<USoundBase> ThrowSound;

	/** Variantes du bruit de pas : une au hasard à chaque pas, jamais deux fois la même de suite. */
	UPROPERTY(EditAnywhere, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> StepSounds;

	/** Matériau d'aperçu quand la pose est possible. */
	UPROPERTY(EditAnywhere, Category = "Precision")
	TObjectPtr<UMaterialInterface> PrecisionValidMaterial;

	/** Matériau d'aperçu quand la pose est bloquée. */
	UPROPERTY(EditAnywhere, Category = "Precision")
	TObjectPtr<UMaterialInterface> PrecisionBlockedMaterial;

	// --- État ---

	/** Dernier résultat du regard du joueur. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Grab")
	FHitResult LookHit;

	/** Étiquettes d'état du joueur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "State")
	FGameplayTagContainer GameplayTags;

	/** Vrai quand le joueur touche le parchemin-boutique. */
	UPROPERTY(Transient, BlueprintReadWrite, Category = "State")
	bool bTouchScroll = false;

	/** Vrai quand le menu pause est ouvert. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "State")
	bool bMenuOpen = false;

	/** Acteur tenu ou équipé. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Grab")
	TObjectPtr<AActor> GrabbedActor;

	/** Composant tenu ou équipé. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Grab")
	TObjectPtr<UPrimitiveComponent> GrabbedComponent;

	/** Objet actuellement regardé. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Grab")
	TObjectPtr<ASFItemBase> CurrentLook;

	/** Dernier acteur visé par la touche E. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Grab")
	TObjectPtr<AActor> EquipActor;

	/** Composant correspondant. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Grab")
	TObjectPtr<UPrimitiveComponent> EquipComp;

	/** État de la main. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Grab")
	ESFHandState HandState = ESFHandState::Idle;

	/** Vrai pendant la rotation de l'objet tenu. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Grab")
	bool bRotating = false;

	/** Rotation de l'objet tenu par rapport à la caméra. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Grab")
	FRotator HeldRelRotation = FRotator::ZeroRotator;

	/** Force de lancer chargée. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Throw")
	float ThrowForce = 0.f;

	/** Vrai en mode construction précise. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Precision")
	bool bPrecisionMode = false;

	// --- Fonctions ---

	/** Déplace le joueur (droite / avant). */
	UFUNCTION(BlueprintCallable, Category = "Movement")
	void Move(float Right, float Forward);

	/** Oriente la caméra, ou tourne l'objet tenu si le clic droit est maintenu. */
	UFUNCTION(BlueprintCallable, Category = "Movement")
	void Aim(float Yaw, float Pitch);

	/** Vrai si le joueur tient un objet physique. */
	UFUNCTION(BlueprintPure, Category = "Grab")
	bool IsGrabbing() const { return HandState == ESFHandState::Grabbing; }

	/** Vrai si le joueur a un outil équipé. */
	UFUNCTION(BlueprintPure, Category = "Grab")
	bool IsEquipped() const { return HandState == ESFHandState::Equipped; }

	/** Attrape l'objet visé. */
	UFUNCTION(BlueprintCallable, Category = "Grab")
	void GrabObject();

	/** Relâche l'objet tenu, en le lançant si demandé. */
	UFUNCTION(BlueprintCallable, Category = "Grab")
	void ReleaseObject(bool bThrow);

	/** Équipe l'objet visé ou tenu. */
	UFUNCTION(BlueprintCallable, Category = "Grab")
	void EquipItem();

	/** Repose l'outil équipé, en le lançant si demandé. */
	UFUNCTION(BlueprintCallable, Category = "Grab")
	void UnEquip(bool bThrow);

	/** Action principale de l'outil. */
	UFUNCTION(BlueprintCallable, Category = "Tool")
	void UsePrimary();

	/** Action secondaire de l'outil. */
	UFUNCTION(BlueprintCallable, Category = "Tool")
	void UseSecondary();

	/** Fige ou défige la construction tenue ou visée. */
	UFUNCTION(BlueprintCallable, Category = "Build")
	void FreezeBuild();

	/** Allume ou éteint l'objet regardé. */
	UFUNCTION(BlueprintCallable, Category = "Build")
	void TurnOnOff();

	/** Ouvre la boutique. */
	UFUNCTION(BlueprintCallable, Category = "UI")
	void OpenShop();

	/** Event : regard, charge de lancer, pas et construction précise. */
	virtual void Tick(float DeltaSeconds) override;

	/** Branche les commandes du joueur. */
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

protected:
	/** Event : affiche l'interface et règle le saut. */
	virtual void BeginPlay() override;

	/** Event : arrête d'écouter les réglages. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Event : un réglage a changé (champ de vision). */
	void OnSettingsChanged();

	/** Vrai si le tremblement de caméra est permis (désactivé par « réduction des effets »). */
	bool IsCameraShakeAllowed() const;

	/** Event : action « regarder ». */
	void OnLook(const FInputActionValue& Value);

	/** Event : action « se déplacer ». */
	void OnMove(const FInputActionValue& Value);

	/** Event : clic droit, début d'appui. */
	void OnRightClickStarted();

	/** Event : clic droit maintenu. */
	void OnRightClickTriggered();

	/** Event : clic droit relâché. */
	void OnRightClickCompleted();

	/** Event : clic gauche, début d'appui. */
	void OnLeftClickStarted();

	/** Event : clic gauche maintenu. */
	void OnLeftClickTriggered();

	/** Event : touche d'équipement. */
	void OnEquipStarted();

	/** Event : bascule entre course et marche. */
	void OnSprint();

	/** Event : touche de construction précise. */
	void OnPrecisionBuild();

	/** Event : annule la sélection en construction précise. */
	void OnReleaseSelection();

	/** Event : tourne la construction sélectionnée. */
	void OnRotateMode();

	/** Event : molette de la souris (distance ou sensibilité). */
	void OnMouseWheel(float AxisValue);

	/** Event : touche P, ouvre ou ferme le menu pause. */
	void OnPauseKey();

	/** Event : touche E près du parchemin, ouvre la boutique. */
	void OnShopKey();

	/** Event : le joueur touche le parchemin-boutique. */
	UFUNCTION()
	void OnCapsuleBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Met à jour l'objet regardé et son contour. */
	void TraceFunction();

	/** Suit l'objet tenu après le lancer de rayon. */
	void UpdateLookAndCarry();

	/** Vrai si l'acteur visé n'est pas celui sur lequel le joueur est debout. */
	bool CheckBelow(const AActor* Target) const;

	/** Place la cible du HandleComp devant la caméra. */
	void UpdateHeldTransform();

	/** Tourne l'objet tenu en repère caméra. */
	void RotateHeld(float DYaw, float DPitch, float DRoll);

	/** Gère la charge et le lancer avec la touche E. */
	void ThrowChargeUpdate(float DeltaSeconds);

	/** Joue les bruits de pas. */
	void FootstepUpdate(float DeltaSeconds);

	/** Dernière variante de pas jouée. */
	int32 LastStepSound = INDEX_NONE;

	/** Entre ou sort du mode construction précise. */
	void TogglePrecisionBuild();

	/** Sélectionne la construction visée. */
	void SelectPrecisionBuilding();

	/** Met à jour la grille et l'aperçu. */
	void UpdatePrecisionBuild();

	/** Pose la construction à l'emplacement de l'aperçu. */
	void PlacePrecisionBuilding();

	/** Annule la sélection et réaffiche la construction. */
	void ClearPrecisionBuilding();

	/** Tourne la construction de 30 degrés. */
	void RotatePrecisionBuilding();

	/** Cherche un sol plat sous le point visé. */
	bool FindPrecisionFloor(FVector& OutFloorPoint) const;

	/** Affiche l'aperçu et vérifie s'il y a la place. */
	void ShowPrecisionGhost(const FVector& FloorPoint);

	/** Colore l'aperçu. */
	void SetPrecisionGhostColor(bool bCanPlace);

	/** Caméra posée dans le Blueprint. */
	UPROPERTY(Transient)
	TObjectPtr<UCameraComponent> CameraComp;

	/** HandleComp posé dans le Blueprint. */
	UPROPERTY(Transient)
	TObjectPtr<UPhysicsHandleComponent> HandleComp;

	/** Point d'attache des outils. */
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> ItemAnchor;

	/** Aperçu de construction. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> GhostMesh;

	/** Grille de construction. */
	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> GridComp;

	/** Menu pause ouvert. */
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> PauseMenuWidget;

	/** Construction en cours de placement. */
	UPROPERTY(Transient)
	TObjectPtr<ASFBuildBase> PrecisionBuilding;

	/** La construction simulait la physique avant sélection. */
	bool bPrecisionWasSimulating = false;

	/** La construction avait son Tick actif avant sélection. */
	bool bPrecisionWasTicking = false;

	/** Orientation de l'aperçu. */
	float PrecisionYaw = 0.f;

	/** Vrai si la pose est possible. */
	bool bPrecisionValid = false;

	/** Temps d'appui sur E. */
	float EHoldTime = 0.f;

	/** E était enfoncée à la frame précédente. */
	bool bEPrev = false;

	/** Une charge de lancer est en cours. */
	bool bChargingThrow = false;

	/** La main était occupée à la frame précédente. */
	bool bNonIdlePrev = false;

	/** Temps depuis le dernier son de charge. */
	float ChargeSfxTimer = 0.f;

	/** Distance parcourue depuis le dernier pas. */
	float StepDistance = 0.f;

	/** État de la bascule de course. */
	bool bSprintToggle = false;
};
