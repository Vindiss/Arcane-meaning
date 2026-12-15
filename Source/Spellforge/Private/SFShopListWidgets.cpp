#include "SFShopListWidgets.h"
#include "SFGameInstance.h"
#include "SFShopEntryWidget.h"
#include "Components/VerticalBox.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
	/** Ajoute à la boîte une ligne pour l'article donné. */
	void SFAddEntry(UUserWidget* List, const TCHAR* BoxName, TSubclassOf<USFShopEntryWidget> EntryClass, int32 Index)
	{
		UVerticalBox* Box = Cast<UVerticalBox>(List->GetWidgetFromName(BoxName));
		if (!Box || !EntryClass)
		{
			return;
		}
		if (USFShopEntryWidget* Entry = CreateWidget<USFShopEntryWidget>(List->GetOwningPlayer(), EntryClass))
		{
			Entry->ItemIndex = Index;
			Box->AddChildToVerticalBox(Entry);
		}
	}
}

/** Event : crée une ligne par artéfact débloqué. */
void USFShopArtefactListWidget::NativeConstruct()
{
	Super::NativeConstruct();
	UKismetSystemLibrary::PrintString(this, TEXT("Hello"));
	const USFGameInstance* Game = Cast<USFGameInstance>(GetGameInstance());
	if (!Game)
	{
		return;
	}
	for (int32 Index = 0; Index < Game->ShopArtefacts.Num(); ++Index)
	{
		if (Game->ShopArtefacts[Index].Debloquer <= Game->AllMoneyInGame)
		{
			SFAddEntry(this, TEXT("Listearticle"), EntryClass, Index);
		}
	}
}

/** Event : crée une ligne par amélioration débloquée et pas encore achetée. */
void USFShopUpgradeListWidget::NativeConstruct()
{
	Super::NativeConstruct();
	const USFGameInstance* Game = Cast<USFGameInstance>(GetGameInstance());
	if (!Game)
	{
		return;
	}
	for (int32 Index = 0; Index < Game->ShopUpgrades.Num(); ++Index)
	{
		const FSFShopItem& Item = Game->ShopUpgrades[Index];
		if (Item.Debloquer <= Game->AllMoneyInGame && !Item.Acheter)
		{
			SFAddEntry(this, TEXT("Listeamelioration"), EntryClass, Index);
		}
	}
}
