// Écran Options (GDD 18.3) : contrôles, audio, langue, graphismes, réduction des effets.
// La mise en page est construite en C++ ; un Widget Blueprint enfant peut la remplacer.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/SlateWrapperTypes.h"
#include "Templates/SubclassOf.h"
#include "SFOptionsWidget.generated.h"

class APlayerController;
class UCheckBox;
class UComboBoxString;
class USlider;
class UTextBlock;
class USFSettingsSubsystem;

UCLASS()
class SPELLFORGE_API USFOptionsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Ouvre l'écran Options par-dessus le menu courant (classe native si aucune n'est donnée). */
	static USFOptionsWidget* Open(APlayerController* Owner, TSubclassOf<USFOptionsWidget> WidgetClass);

protected:
	/** Event : construit la mise en page si le Widget Blueprint n'en a pas. */
	virtual void NativeOnInitialized() override;

	/** Event : affiche les réglages actuels. */
	virtual void NativeConstruct() override;

	/** Event : enregistre les réglages à la fermeture. */
	virtual void NativeDestruct() override;

private:
	/** Crée tous les éléments de l'écran. */
	void BuildLayout();

	/** Ajoute une ligne « libellé + contrôle » et renvoie la boîte du contrôle. */
	class UHorizontalBox* AddRow(class UVerticalBox* List, const FText& Label);

	/** Ajoute un curseur et son texte de valeur dans une ligne. */
	USlider* AddSlider(class UHorizontalBox* Row, float Min, float Max, float Step, TObjectPtr<UTextBlock>& ValueText);

	/** Crée un texte avec la taille indiquée. */
	UTextBlock* MakeText(const FText& Text, int32 Size);

	/** Recopie les réglages dans les contrôles. */
	void RefreshControls();

	/** Met à jour les textes de valeur des curseurs. */
	void RefreshValueTexts();

	/** Event : sensibilité modifiée. */
	UFUNCTION()
	void OnSensitivityChanged(float Value);

	/** Event : champ de vision modifié. */
	UFUNCTION()
	void OnFovChanged(float Value);

	/** Event : volume de la musique modifié. */
	UFUNCTION()
	void OnMusicChanged(float Value);

	/** Event : volume des effets sonores modifié. */
	UFUNCTION()
	void OnSfxChanged(float Value);

	/** Event : langue choisie. */
	UFUNCTION()
	void OnLanguageChanged(FString Item, ESelectInfo::Type SelectionType);

	/** Event : qualité graphique choisie. */
	UFUNCTION()
	void OnQualityChanged(FString Item, ESelectInfo::Type SelectionType);

	/** Event : case « réduction des effets » cochée ou décochée. */
	UFUNCTION()
	void OnReduceEffectsChanged(bool bChecked);

	/** Event : bouton « Valeurs par défaut ». */
	UFUNCTION()
	void OnResetClicked();

	/** Event : bouton « Retour ». */
	UFUNCTION()
	void OnBackClicked();

	UPROPERTY(Transient)
	TObjectPtr<USlider> SensitivitySlider;

	UPROPERTY(Transient)
	TObjectPtr<USlider> FovSlider;

	UPROPERTY(Transient)
	TObjectPtr<USlider> MusicSlider;

	UPROPERTY(Transient)
	TObjectPtr<USlider> SfxSlider;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SensitivityText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FovText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MusicText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SfxText;

	UPROPERTY(Transient)
	TObjectPtr<UComboBoxString> LanguageBox;

	UPROPERTY(Transient)
	TObjectPtr<UComboBoxString> QualityBox;

	UPROPERTY(Transient)
	TObjectPtr<UCheckBox> ReduceEffectsBox;

	/** Vrai pendant la recopie des réglages, pour ignorer les événements des contrôles. */
	bool bRefreshing = false;
};
