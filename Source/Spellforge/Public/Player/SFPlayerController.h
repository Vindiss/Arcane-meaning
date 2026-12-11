// SpellForge - contrôleur du joueur : entrées et réglages de caméra (sf-02).

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "SFPlayerController.generated.h"

class ASFCharacter;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/**
 * Diffusé quand le joueur appuie sur B pour changer de mode de construction.
 * Déclenché par ASFPlayerController. Écouté par la construction (sf-06).
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSFOnBuildModeCycleRequestedSignature);

/**
 * Lie les entrées Enhanced Input au personnage et applique le champ de vision et la sensibilité de la souris.
 * Les actions et le contexte laissés vides sont créés en C++ avec les touches du GDD §6.2.
 * Un contexte fourni par un asset doit s'accompagner de toutes ses actions.
 */
UCLASS()
class SPELLFORGE_API ASFPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/**
	 * Change le champ de vision (appelé par les options, sf-08).
	 * @param NewFieldOfView  Angle horizontal en degrés, borné entre MinFieldOfView et MaxFieldOfView.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Options")
	void SetFieldOfView(float NewFieldOfView);

	/**
	 * Champ de vision actuel.
	 * @return Angle en degrés.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Options")
	float GetFieldOfView() const { return FieldOfView; }

	/**
	 * Change la sensibilité de la souris (appelé par les options, sf-08).
	 * @param NewSensitivity  Multiplicateur, borné entre MinMouseSensitivity et MaxMouseSensitivity.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Options")
	void SetMouseSensitivity(float NewSensitivity);

	/**
	 * Sensibilité actuelle de la souris.
	 * @return Multiplicateur (1 = défaut).
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Options")
	float GetMouseSensitivity() const { return MouseSensitivity; }

	/**
	 * Demande le mode de construction suivant : diffuse OnBuildModeCycleRequested puis l'événement Blueprint.
	 * Appelée par la touche B.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Building")
	void RequestBuildModeCycle();

	/** Diffusé à chaque demande de changement de mode (voir FSFOnBuildModeCycleRequestedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Building")
	FSFOnBuildModeCycleRequestedSignature OnBuildModeCycleRequested;

	/** Déclenché après OnBuildModeCycleRequested, pour relayer vers la construction depuis le Blueprint. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Building")
	void ReceiveBuildModeCycleRequested();

protected:
	/** Crée les entrées manquantes, ajoute le contexte et lie les actions. */
	virtual void SetupInputComponent() override;

	/**
	 * Applique le champ de vision au personnage pris en main.
	 * @param InPawn  Pion possédé.
	 */
	virtual void OnPossess(APawn* InPawn) override;

	/** Contexte d'entrée du joueur ; vide : contexte créé en C++. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Input")
	TObjectPtr<UInputMappingContext> PlayerMappingContext;

	/** Priorité du contexte, supérieure à celle de IMC_Default. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Input")
	int32 MappingPriority = 1;

	/** Déplacement (Axis2D). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Input")
	TObjectPtr<UInputAction> MoveAction;

	/** Regard à la souris (Axis2D). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Input")
	TObjectPtr<UInputAction> LookAction;

	/** Saut (Espace). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Input")
	TObjectPtr<UInputAction> JumpAction;

	/** Sprint (Maj gauche). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Input")
	TObjectPtr<UInputAction> SprintAction;

	/** Utiliser (LMB). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Input")
	TObjectPtr<UInputAction> UseAction;

	/** Prendre, interagir, tourner (RMB). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Input")
	TObjectPtr<UInputAction> GrabAction;

	/** Lâcher et lancer (A). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Input")
	TObjectPtr<UInputAction> ReleaseAction;

	/** Mode de construction (B). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Input")
	TObjectPtr<UInputAction> BuildModeAction;

	/** Champ de vision en degrés (GDD §6.5 : 90). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Options", meta = (ClampMin = "5", ClampMax = "170"))
	float FieldOfView = 90.f;

	/** Champ de vision minimal réglable. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Options")
	float MinFieldOfView = 60.f;

	/** Champ de vision maximal réglable. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Options")
	float MaxFieldOfView = 120.f;

	/** Multiplicateur de sensibilité de la souris. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Options", meta = (ClampMin = "0.01"))
	float MouseSensitivity = 1.f;

	/** Sensibilité minimale réglable. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Options")
	float MinMouseSensitivity = 0.1f;

	/** Sensibilité maximale réglable. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Options")
	float MaxMouseSensitivity = 5.f;

private:
	/** Crée les actions non renseignées et, sans contexte, le contexte avec les touches par défaut. */
	void CreateDefaultInputs();

	/** Applique FieldOfView à la caméra du personnage, ou au gestionnaire de caméra. */
	void ApplyFieldOfView();

	/**
	 * Personnage SpellForge possédé.
	 * @return Personnage, ou nul.
	 */
	ASFCharacter* GetSFCharacter() const;

	/**
	 * Handler du déplacement.
	 * @param Value  Axe 2D.
	 */
	void HandleMove(const FInputActionValue& Value);

	/**
	 * Handler du regard : applique la sensibilité.
	 * @param Value  Axe 2D.
	 */
	void HandleLook(const FInputActionValue& Value);

	/** Handler : début du saut. */
	void HandleJumpStarted();

	/** Handler : fin du saut. */
	void HandleJumpStopped();

	/** Handler : début du sprint. */
	void HandleSprintStarted();

	/** Handler : fin du sprint. */
	void HandleSprintStopped();

	/** Handler : appui sur Utiliser. */
	void HandleUse();

	/** Handler : appui sur Prendre. */
	void HandleGrabStarted();

	/** Handler : relâchement de Prendre. */
	void HandleGrabCompleted();

	/** Handler : Prendre interrompu. */
	void HandleGrabCanceled();

	/** Handler : appui sur Lâcher. */
	void HandleReleaseStarted();

	/** Handler : relâchement de Lâcher. */
	void HandleReleaseCompleted();

	/** Handler : Lâcher interrompu. */
	void HandleReleaseCanceled();
};
