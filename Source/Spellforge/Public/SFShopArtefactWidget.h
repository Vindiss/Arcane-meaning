// Ligne d'artéfact (ancienne logique de WBP_Artefacte).
#pragma once

#include "CoreMinimal.h"
#include "SFShopEntryWidget.h"
#include "SFShopArtefactWidget.generated.h"

UCLASS()
class SPELLFORGE_API USFShopArtefactWidget : public USFShopEntryWidget
{
	GENERATED_BODY()

public:
	/** Position où apparaît l'artéfact acheté. */
	UPROPERTY(EditAnywhere, Category = "Shop")
	FVector SpawnLocation = FVector(-2200.f, 861.610251f, -0.246797f);

protected:
	/** Renvoie la liste des artéfacts. */
	virtual TArray<FSFShopItem>* GetItems() const override;

	/** Event : achète l'artéfact et le fait apparaître. */
	virtual void OnBuyClicked() override;
};
