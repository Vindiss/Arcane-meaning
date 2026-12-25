// Ligne « commande + touche » de l'écran Options (mise en page : WBP_KeyRow).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SFKeyRowWidget.generated.h"

/** Prévient l'écran Options que le joueur veut changer la touche d'une commande. */
DECLARE_DELEGATE_OneParam(FSFOnKeyRowClicked, FName);

UCLASS(Abstract)
class SPELLFORGE_API USFKeyRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Appelé quand le bouton de la touche est cliqué. */
	FSFOnKeyRowClicked OnClicked;

	/** Remplit la ligne avec le nom de la commande et sa touche. */
	void Setup(FName InCommand, const FText& Label, const FText& KeyName);

	/** Change le texte du bouton (nouvelle touche, ou attente d'une saisie). */
	void SetKeyName(const FText& KeyName);

	/** Commande représentée. */
	FName GetCommand() const { return Command; }

protected:
	/** Event : branche le bouton « KeyButton ». */
	virtual void NativeOnInitialized() override;

private:
	/** Event : le bouton de la touche est cliqué. */
	UFUNCTION()
	void HandleClicked();

	/** Commande représentée. */
	FName Command;
};
