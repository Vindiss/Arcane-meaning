// Menu principal (ancienne logique de WBP_NewGameMenu).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Templates/SubclassOf.h"
#include "SFNewGameMenuWidget.generated.h"

class USFOptionsWidget;
class USFLoadingWidget;

class USFUIFeedback;
class USFUIFeedbackStyle;

UCLASS()
class SPELLFORGE_API USFNewGameMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Sons et animations du menu (DA_MenuFeedback). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	TObjectPtr<USFUIFeedbackStyle> FeedbackStyle;

	/** Niveau lancé par « Nouvelle partie ». */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu")
	FName NewGameLevel;

	/** Écran Options à ouvrir (WBP_Options). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	TSubclassOf<USFOptionsWidget> OptionsWidgetClass;

	/** Vitesse de rotation du cercle d'invocation « CercleImage » (degrés par seconde, 0 = fixe). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	float CircleDegreesPerSecond = 4.f;

	/** Écran de chargement affiché au changement de niveau (WBP_LoadingScreen). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu|Chargement")
	TSubclassOf<USFLoadingWidget> LoadingScreenClass;

	/** Nom de la destination affiché pendant le chargement. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu|Chargement")
	FText LoadingTitle = NSLOCTEXT("SFLoading", "Floor1", "La Vieille Galerie");

protected:
	/** Event : branche les boutons. */
	virtual void NativeConstruct() override;

	/** Event : fait tourner le cercle d'invocation. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** Event : lance une nouvelle partie. */
	UFUNCTION()
	void OnNewGameClicked();

	/** Event : ouvre l'écran Options. */
	UFUNCTION()
	void OnOptionsClicked();

	/** Event : quitte le jeu. */
	UFUNCTION()
	void OnQuitClicked();

private:
	/** Gestionnaire des retours audio et visuels. */
	UPROPERTY(Transient)
	TObjectPtr<USFUIFeedback> Feedback;
};
