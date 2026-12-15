// Listes de la boutique (anciennes logiques de WBP_ListeArtefacte et WBP_ListeAmelioration).
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Templates/SubclassOf.h"
#include "SFShopListWidgets.generated.h"

class USFShopEntryWidget;

UCLASS()
class SPELLFORGE_API USFShopArtefactListWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Widget d'une ligne d'artéfact. */
	UPROPERTY(EditAnywhere, Category = "Shop")
	TSubclassOf<USFShopEntryWidget> EntryClass;

protected:
	/** Event : crée une ligne par artéfact débloqué. */
	virtual void NativeConstruct() override;
};

UCLASS()
class SPELLFORGE_API USFShopUpgradeListWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Widget d'une ligne d'amélioration. */
	UPROPERTY(EditAnywhere, Category = "Shop")
	TSubclassOf<USFShopEntryWidget> EntryClass;

protected:
	/** Event : crée une ligne par amélioration débloquée et pas encore achetée. */
	virtual void NativeConstruct() override;
};
