// Ligne d'amélioration (ancienne logique de WBP_Amelioration).
#pragma once

#include "CoreMinimal.h"
#include "SFShopEntryWidget.h"
#include "SFShopUpgradeWidget.generated.h"

UCLASS()
class SPELLFORGE_API USFShopUpgradeWidget : public USFShopEntryWidget
{
	GENERATED_BODY()

protected:
	/** Renvoie la liste des améliorations. */
	virtual TArray<FSFShopItem>* GetItems() const override;

	/** Event : achète l'amélioration une seule fois. */
	virtual void OnBuyClicked() override;
};
