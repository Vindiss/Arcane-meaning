#include "SFShopUpgradeWidget.h"
#include "SFGameInstance.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"

/** Renvoie la liste des améliorations. */
TArray<FSFShopItem>* USFShopUpgradeWidget::GetItems() const
{
	USFGameInstance* Game = GetShopData();
	return Game ? &Game->ShopUpgrades : nullptr;
}

/** Event : achète l'amélioration une seule fois. */
void USFShopUpgradeWidget::OnBuyClicked()
{
	USFGameInstance* Game = GetShopData();
	if (!Game || !Game->ShopUpgrades.IsValidIndex(ItemIndex) || Game->Money < Price
		|| Game->ShopUpgrades[ItemIndex].Acheter)
	{
		UGameplayStatics::PlaySound2D(this, FailSound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
		return;
	}
	UGameplayStatics::PlaySound2D(this, SuccessSound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
	if (UTextBlock* Text = Cast<UTextBlock>(GetWidgetFromName(TEXT("ButtonText"))))
	{
		Text->SetText(NSLOCTEXT("SpellForge", "Bought", "Acheté"));
	}
	Game->MoneySubtract(Price);
	Game->ShopUpgrades[ItemIndex].Acheter = true;
}
