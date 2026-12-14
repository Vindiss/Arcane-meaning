// SpellForge - écran d'options (GDD §18.3) (sf-08).

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SFOptionsWidget.generated.h"

class UButton;
class UCheckBox;
class USlider;
class UTextBlock;
class UVerticalBox;

/** Diffusé quand l'écran d'options se ferme. Déclenché par USFOptionsWidget::Close, écouté par le menu appelant. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSFOnOptionsClosedSignature);

/**
 * Les sept réglages du GDD. Chaque changement est appliqué immédiatement et enregistré à la fermeture.
 * Si le Blueprint enfant est vide (ou absent), une mise en page par défaut est construite en C++.
 */
UCLASS()
class SPELLFORGE_API USFOptionsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * Construit la mise en page par défaut si l'arbre du widget est vide.
	 * @return Résultat de l'initialisation du widget.
	 */
	virtual bool Initialize() override;

	/** Enregistre les réglages, diffuse OnClosed et retire le widget. */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Options")
	void Close();

	/** Diffusé à la fermeture (voir FSFOnOptionsClosedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Options")
	FSFOnOptionsClosedSignature OnClosed;

protected:
	/** Branche les contrôles et y charge les réglages courants. */
	virtual void NativeConstruct() override;

	/** Curseur de sensibilité (0 à 1, converti vers les bornes). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USlider> SensitivitySlider;

	/** Curseur de champ de vision. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USlider> FovSlider;

	/** Curseur de volume musique. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USlider> MusicSlider;

	/** Curseur de volume SFX. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<USlider> SfxSlider;

	/** Bouton qui passe à la langue suivante. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> LanguageButton;

	/** Bouton qui passe au niveau de qualité suivant. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> QualityButton;

	/** Nom de la langue courante. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LanguageValue;

	/** Nom du niveau de qualité courant (vide : réglage personnalisé). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> QualityValue;

	/** Case « réduction des effets ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCheckBox> ReducedEffectsCheck;

	/** Bouton « Retour ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> BackButton;

	/** Titre. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TitleLabel;

	/** Libellé de la sensibilité. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SensitivityLabel;

	/** Libellé du champ de vision. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FovLabel;

	/** Libellé du volume musique. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MusicLabel;

	/** Libellé du volume SFX. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SfxLabel;

	/** Libellé de la langue. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LanguageLabel;

	/** Libellé de la qualité. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> QualityLabel;

	/** Libellé de la réduction des effets. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ReducedEffectsLabel;

	/** Libellé du bouton « Retour ». */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> BackLabel;

	/** Valeur affichée de la sensibilité. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SensitivityValue;

	/** Valeur affichée du champ de vision. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FovValue;

private:
	/** Crée le panneau, les lignes et les contrôles par défaut. */
	void BuildDefaultLayout();

	/**
	 * Ajoute une ligne « libellé, contrôle, valeur ».
	 * @param Box      Colonne qui reçoit la ligne.
	 * @param Label    Libellé créé.
	 * @param Control  Contrôle de la ligne.
	 * @param Value    Texte de valeur (nullptr : aucun).
	 */
	void AddRow(UVerticalBox* Box, TObjectPtr<UTextBlock>& Label, UWidget* Control, TObjectPtr<UTextBlock>* Value = nullptr);

	/** Place les contrôles sur les réglages courants et réécrit les textes. */
	void LoadFromSettings();

	/** Écrit les libellés dans la langue courante. */
	void RefreshTexts();

	/** Réécrit les valeurs : sensibilité, champ de vision, langue et qualité. */
	void RefreshValues();

	/** Applique les réglages modifiés et prévient les écouteurs. */
	void Commit();

	/**
	 * Déclenché par le curseur de sensibilité.
	 * @param Value  Position (0 à 1).
	 */
	UFUNCTION()
	void HandleSensitivityChanged(float Value);

	/**
	 * Déclenché par le curseur de champ de vision.
	 * @param Value  Position (0 à 1).
	 */
	UFUNCTION()
	void HandleFovChanged(float Value);

	/**
	 * Déclenché par le curseur de musique.
	 * @param Value  Volume (0 à 1).
	 */
	UFUNCTION()
	void HandleMusicChanged(float Value);

	/**
	 * Déclenché par le curseur de SFX.
	 * @param Value  Volume (0 à 1).
	 */
	UFUNCTION()
	void HandleSfxChanged(float Value);

	/** Déclenché par le bouton de langue : passe à la langue suivante. */
	UFUNCTION()
	void HandleLanguageClicked();

	/** Déclenché par le bouton de qualité : passe au niveau suivant (Basse après Épique). */
	UFUNCTION()
	void HandleQualityClicked();

	/**
	 * Déclenché par la case « réduction des effets ».
	 * @param bChecked  Nouvel état.
	 */
	UFUNCTION()
	void HandleReducedEffectsChanged(bool bChecked);

	/** Déclenché par le bouton « Retour ». */
	UFUNCTION()
	void HandleBackClicked();

	/** Vrai pendant le remplissage des contrôles : leurs événements sont alors ignorés. */
	bool bLoading = false;
};
