// Contrôleur du joueur (ancienne logique de BP_FirstPersonPlayerController).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Templates/SubclassOf.h"
#include "SFPlayerController.generated.h"

class UInputMappingContext;
class UUserWidget;

UCLASS()
class SPELLFORGE_API ASFPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/** Commandes de base. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	/** Commandes de la souris (hors mobile). */
	UPROPERTY(EditAnywhere, Category = "Input")
	TObjectPtr<UInputMappingContext> MouseLookMappingContext;

	/** Interface tactile pour mobile. */
	UPROPERTY(EditAnywhere, Category = "Input")
	TSubclassOf<UUserWidget> TouchControlsWidgetClass;

	/** Force l'interface tactile sur PC (test). */
	UPROPERTY(EditAnywhere, Category = "Input")
	bool bForceTouchControls = false;

protected:
	/** Event : active les commandes du joueur local. */
	virtual void BeginPlay() override;

private:
	/** Vrai si l'interface tactile doit être utilisée. */
	bool ShouldUseTouchControls() const;

private:
	/** Installe le contexte d'entrée avec les touches choisies par le joueur. */
	void ApplyKeyBindings();

	/** Copie du contexte d'entrée actuellement active. */
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> ActiveMappingContext;
};
