// Menu pause (ancienne logique de WBP_MenuPause).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SFPauseMenuWidget.generated.h"

UCLASS()
class SPELLFORGE_API USFPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Niveau du menu principal. */
	UPROPERTY(EditAnywhere, Category = "Menu")
	FName MenuLevel = TEXT("LVL_Menu");

protected:
	/** Event : affiche la souris et branche les boutons. */
	virtual void NativeConstruct() override;

private:
	/** Event : retourne au menu principal. */
	UFUNCTION()
	void OnMenuClicked();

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
