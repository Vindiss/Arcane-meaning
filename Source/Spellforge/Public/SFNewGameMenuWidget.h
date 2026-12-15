// Menu principal (ancienne logique de WBP_NewGameMenu).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SFNewGameMenuWidget.generated.h"

UCLASS()
class SPELLFORGE_API USFNewGameMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Niveau lancé par « Nouvelle partie ». */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Menu")
	FName NewGameLevel;

protected:
	/** Event : branche les boutons. */
	virtual void NativeConstruct() override;

private:
	/** Event : lance une nouvelle partie. */
	UFUNCTION()
	void OnNewGameClicked();

	/** Event : quitte le jeu. */
	UFUNCTION()
	void OnQuitClicked();
};
