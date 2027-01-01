// Interface de jeu (ancienne logique de WBP_HUDPlayer). La mise en page reste dans le Widget Blueprint.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SFHudWidget.generated.h"

UCLASS()
class SPELLFORGE_API USFHudWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	/** Event : cache les restes de l'ancien combo. */
	virtual void NativeConstruct() override;

	/** Event : met à jour l'aide des touches et l'argent. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** Affiche l'argent disponible. */
	void UpdateMoney();

	/** Affiche les touches utiles selon ce que le joueur tient ou regarde. */
	void UpdateKeyHints();

	/** Cache les anciens éléments du combo du chariot de vente tant qu'ils sont encore dans le Widget Blueprint. */
	void HideObsoleteComboWidgets();
};
