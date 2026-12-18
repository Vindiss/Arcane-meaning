// Menu principal (ancienne logique de WBP_NewGameMenu).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Templates/SubclassOf.h"
#include "SFNewGameMenuWidget.generated.h"

class USFOptionsWidget;

UCLASS()
class SPELLFORGE_API USFNewGameMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Niveau lancé par « Nouvelle partie ». */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu")
	FName NewGameLevel;

	/** Écran Options à ouvrir (l'écran natif si vide). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu")
	TSubclassOf<USFOptionsWidget> OptionsWidgetClass;

protected:
	/** Event : branche les boutons. */
	virtual void NativeConstruct() override;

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
};
