// Menu pause (ancienne logique de WBP_MenuPause).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Templates/SubclassOf.h"
#include "SFPauseMenuWidget.generated.h"

class USFOptionsWidget;
class USFLoadingWidget;

class USFUIFeedback;
class USFUIFeedbackStyle;

UCLASS()
class SPELLFORGE_API USFPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Sons et animations du menu (DA_MenuFeedback). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	TObjectPtr<USFUIFeedbackStyle> FeedbackStyle;

	/** Niveau du menu principal. */
	UPROPERTY(EditAnywhere, Category = "Menu")
	FName MenuLevel = TEXT("LVL_Menu");

	/** Écran Options à ouvrir (WBP_Options). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	TSubclassOf<USFOptionsWidget> OptionsWidgetClass;

	/** Écran de chargement affiché au changement de niveau (WBP_LoadingScreen). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu|Chargement")
	TSubclassOf<USFLoadingWidget> LoadingScreenClass;

	/** Nom de la destination affiché pendant le chargement. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu|Chargement")
	FText LoadingTitle = NSLOCTEXT("SFLoading", "MainMenu", "Menu principal");

protected:
	/** Event : affiche la souris et branche les boutons. */
	virtual void NativeConstruct() override;

	/** Event : anime les boutons. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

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

private:
	/** Gestionnaire des retours audio et visuels. */
	UPROPERTY(Transient)
	TObjectPtr<USFUIFeedback> Feedback;
};
