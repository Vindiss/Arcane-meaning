// Interface de jeu (ancienne logique de WBP_HUDPlayer). La mise en page reste dans le Widget Blueprint.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SFHudWidget.generated.h"

class ASFElevator;

UCLASS()
class SPELLFORGE_API USFHudWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	/** Event : retrouve l'ascenseur et écoute ses combos. */
	virtual void NativeConstruct() override;

	/** Event : met à jour l'aide des touches, l'argent et le minuteur. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** Affiche l'argent disponible. */
	void UpdateMoney();

	/** Avance la jauge de temps de l'ascenseur. */
	void UpdateElevatorTimer();

	/** Affiche les touches utiles selon ce que le joueur tient ou regarde. */
	void UpdateKeyHints();

	/** Event : le nombre de minerais du combo a changé. */
	UFUNCTION()
	void OnComboChanged(int32 ComboCount);

	/** Event : un combo commence. */
	UFUNCTION()
	void OnComboStarted();

	/** Event : le combo est terminé. */
	UFUNCTION()
	void OnComboFinished();

	/** Affiche ou cache les éléments du combo. */
	void SetComboVisible(ESlateVisibility NewVisibility);

	/** Ascenseur observé. */
	UPROPERTY(Transient)
	TObjectPtr<ASFElevator> Elevator;
};
