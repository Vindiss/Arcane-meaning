// SpellForge - menu pause (GDD §18.2) (sf-08).

#pragma once

#include "CoreMinimal.h"
#include "UI/SFMenuWidgetBase.h"
#include "SFPauseMenuWidget.generated.h"

class UButton;

/** Parent C++ du menu pause : Reprendre, Options, Sauvegarder, Menu principal. Met le jeu en pause. */
UCLASS(Abstract)
class SPELLFORGE_API USFPauseMenuWidget : public USFMenuWidgetBase
{
	GENERATED_BODY()

public:
	/**
	 * Constructeur : niveau du menu principal par défaut.
	 * @param ObjectInitializer  Initialiseur UObject.
	 */
	USFPauseMenuWidget(const FObjectInitializer& ObjectInitializer);

	/** Ferme le menu, reprend le jeu et rend la souris au jeu. */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Menu")
	void Resume();

protected:
	/** Met le jeu en pause et branche les boutons. */
	virtual void NativeConstruct() override;

	/** Écrit les libellés des boutons. */
	virtual void RefreshTexts() override;

	/** Niveau chargé par « Menu principal ». */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Menu")
	TSoftObjectPtr<UWorld> MainMenuLevel;

	/** Bouton « Reprendre ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ResumeButton;

	/** Bouton « Options ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> OptionsButton;

	/** Bouton « Sauvegarder ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> SaveButton;

	/** Bouton « Menu principal ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> MainMenuButton;

	/** Libellé de « Reprendre ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ResumeLabel;

	/** Libellé de « Options ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> OptionsLabel;

	/** Libellé de « Sauvegarder ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SaveLabel;

	/** Libellé de « Menu principal ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MainMenuLabel;

	/** Résultat de la sauvegarde. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StatusText;

private:
	/** Déclenché par le clic sur « Reprendre ». */
	UFUNCTION()
	void HandleResumeClicked();

	/** Déclenché par le clic sur « Options ». */
	UFUNCTION()
	void HandleOptionsClicked();

	/** Déclenché par le clic sur « Sauvegarder ». */
	UFUNCTION()
	void HandleSaveClicked();

	/**
	 * Déclenché par le clic sur « Menu principal » : sauvegarde puis charge le menu. Si la sauvegarde échoue,
	 * le menu reste ouvert ; un second clic quitte quand même.
	 */
	UFUNCTION()
	void HandleMainMenuClicked();

	/**
	 * Sauvegarde la partie et affiche le résultat.
	 * @return true si l'écriture a réussi.
	 */
	bool SaveAndReport();

	/** Vrai après un échec signalé par « Menu principal ». */
	bool bLeaveWithoutSaving = false;
};
