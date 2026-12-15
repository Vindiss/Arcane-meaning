#include "SFShopEntryWidget.h"
#include "SFGameInstance.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Sound/SoundBase.h"

/** Renvoie l'instance de jeu. */
USFGameInstance* USFShopEntryWidget::GetShopData() const
{
	return Cast<USFGameInstance>(GetGameInstance());
}

/** Event : affiche l'article et branche le bouton. */
void USFShopEntryWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UButton* Button = Cast<UButton>(GetWidgetFromName(TEXT("Button_0"))))
	{
		Button->OnClicked.AddUniqueDynamic(this, &USFShopEntryWidget::OnBuyClicked);
	}
	const USFGameInstance* Game = GetShopData();
	const TArray<FSFShopItem>* Items = GetItems();
	if (!Game || !Items || !Items->IsValidIndex(ItemIndex))
	{
		return;
	}
	const FSFShopItem& Item = (*Items)[ItemIndex];
	if (Item.Debloquer > Game->AllMoneyInGame)
	{
		return;
	}
	Price = Item.Prix;
	if (UTextBlock* Text = Cast<UTextBlock>(GetWidgetFromName(TEXT("Prix_T"))))
	{
		Text->SetText(FText::Format(NSLOCTEXT("SpellForge", "Price", "{0} $"), FText::AsNumber(Item.Prix)));
	}
	if (UTextBlock* Text = Cast<UTextBlock>(GetWidgetFromName(TEXT("Nom_T"))))
	{
		Text->SetText(Item.Nom);
	}
}
