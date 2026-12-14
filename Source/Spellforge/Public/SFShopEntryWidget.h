// Ligne d'article de la boutique (anciennes logiques de WBP_Artefacte et WBP_Amelioration).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SFTypes.h"
#include "SFShopEntryWidget.generated.h"

class USoundBase;

class USFGameInstance;

UCLASS(Abstract)
class SPELLFORGE_API USFShopEntryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Numéro de l'article dans la liste. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	int32 ItemIndex = 0;

	/** Son d'achat réussi. */
	UPROPERTY(EditAnywhere, Category = "Shop")
	TObjectPtr<USoundBase> SuccessSound;

	/** Son d'achat refusé. */
	UPROPERTY(EditAnywhere, Category = "Shop")
	TObjectPtr<USoundBase> FailSound;

protected:
	/** Event : affiche l'article et branche le bouton. */
	virtual void NativeConstruct() override;

	/** Renvoie la liste d'articles concernée. */
	virtual TArray<FSFShopItem>* GetItems() const { return nullptr; }

	/** Event : clic sur le bouton d'achat. */
	UFUNCTION()
	virtual void OnBuyClicked() {}

	/** Renvoie l'instance de jeu. */
	USFGameInstance* GetShopData() const;

	/** Prix affiché. */
	int32 Price = 0;
};
