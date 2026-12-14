// SpellForge - menu principal (GDD §18.2) (sf-08).

#pragma once

#include "CoreMinimal.h"
#include "UI/SFMenuWidgetBase.h"
#include "SFMainMenuWidget.generated.h"

class UButton;

/** Parent C++ du menu principal : Lancer, Options, Quitter. */
UCLASS(Abstract)
class SPELLFORGE_API USFMainMenuWidget : public USFMenuWidgetBase
{
	GENERATED_BODY()

public:
	/**
	 * Constructeur : niveau de jeu par défaut.
	 * @param ObjectInitializer  Initialiseur UObject.
	 */
	USFMainMenuWidget(const FObjectInitializer& ObjectInitializer);

protected:
	/** Branche les boutons et coupe la sauvegarde automatique pendant le menu. */
	virtual void NativeConstruct() override;

	/** Écrit les libellés des boutons. */
	virtual void RefreshTexts() override;

	/** Niveau chargé par « Lancer ». */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Menu")
	TSoftObjectPtr<UWorld> GameLevel;

	/** Bouton « Lancer ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> PlayButton;

	/** Bouton « Options ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> OptionsButton;

	/** Bouton « Quitter ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> QuitButton;

	/** Libellé de « Lancer ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PlayLabel;

	/** Libellé de « Options ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> OptionsLabel;

	/** Libellé de « Quitter ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> QuitLabel;

private:
	/** Déclenché par le clic sur « Lancer » : réactive la sauvegarde automatique et charge le niveau. */
	UFUNCTION()
	void HandlePlayClicked();

	/** Déclenché par le clic sur « Options ». */
	UFUNCTION()
	void HandleOptionsClicked();

	/** Déclenché par le clic sur « Quitter » : ferme le jeu (la sauvegarde de fermeture est automatique). */
	UFUNCTION()
	void HandleQuitClicked();
};
