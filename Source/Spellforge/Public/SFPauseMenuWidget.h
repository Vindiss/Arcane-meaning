// Menu pause (ancienne logique de WBP_MenuPause).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Templates/SubclassOf.h"
#include "SFPauseMenuWidget.generated.h"

class USFOptionsWidget;

UCLASS()
class SPELLFORGE_API USFPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Niveau du menu principal. */
	UPROPERTY(EditAnywhere, Category = "Menu")
	FName MenuLevel = TEXT("LVL_Menu");

	/** Écran Options à ouvrir (l'écran natif si vide). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu")
	TSubclassOf<USFOptionsWidget> OptionsWidgetClass;

protected:
	/** Event : affiche la souris et branche les boutons. */
	virtual void NativeConstruct() override;

private:
	/** Event : retourne au menu principal. */
	UFUNCTION()
	void OnMenuClicked();

	/** Event : ouvre l'écran Options. */
	UFUNCTION()
	void OnOptionsClicked();

	/** Event : quitte le jeu. */
	UFUNCTION()
	void OnQuitClicked();

	/** Event : ferme le menu et reprend le jeu. */
	UFUNCTION()
	void OnCloseClicked();

	/** Event : supprime tous les minerais du niveau. */
	UFUNCTION()
	void OnClearMineralsClicked();
};
