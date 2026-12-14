// SpellForge - base commune des menus (sf-08).

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SFMenuWidgetBase.generated.h"

class UTextBlock;
class USFOptionsWidget;

/** Gère la souris, l'ouverture des options et la mise à jour des textes d'un menu. */
UCLASS(Abstract)
class SPELLFORGE_API USFMenuWidgetBase : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * Constructeur : écran d'options C++ par défaut.
	 * @param ObjectInitializer  Initialiseur UObject.
	 */
	USFMenuWidgetBase(const FObjectInitializer& ObjectInitializer);

	/** Masque ce menu et affiche l'écran d'options par-dessus. */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Menu")
	void OpenOptions();

protected:
	/** Affiche la souris, passe en saisie interface et écrit les textes. */
	virtual void NativeConstruct() override;

	/** Retire l'écran d'options s'il est resté ouvert. */
	virtual void NativeDestruct() override;

	/** Écrit les textes du menu dans la langue courante. */
	virtual void RefreshTexts() {}

	/**
	 * Affiche ou masque la souris et choisit le mode de saisie.
	 * @param bMenu  true pour un menu, false pour revenir au jeu.
	 */
	void SetMenuInput(bool bMenu);

	/**
	 * Écrit un texte de la String Table dans un libellé, s'il existe.
	 * @param Label  Libellé (peut être nul).
	 * @param Key    Clé du texte.
	 */
	static void SetLabel(UTextBlock* Label, const TCHAR* Key);

	/** Écran d'options à ouvrir. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Menu")
	TSubclassOf<USFOptionsWidget> OptionsWidgetClass;

private:
	/** Déclenché par USFOptionsWidget::OnClosed (bouton Retour) : réaffiche le menu. */
	UFUNCTION()
	void HandleOptionsClosed();

	/** Écran d'options ouvert. */
	UPROPERTY(Transient)
	TObjectPtr<USFOptionsWidget> OptionsWidget;
};
