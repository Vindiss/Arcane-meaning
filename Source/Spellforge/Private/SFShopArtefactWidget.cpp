#include "SFShopArtefactWidget.h"
#include "SFGameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

/** Renvoie la liste des artéfacts. */
TArray<FSFShopItem>* USFShopArtefactWidget::GetItems() const
{
	USFGameInstance* Game = GetShopData();
	return Game ? &Game->ShopArtefacts : nullptr;
}

/** Event : achète l'artéfact et le fait apparaître. */
void USFShopArtefactWidget::OnBuyClicked()
{
	USFGameInstance* Game = GetShopData();
	if (!Game || !Game->ShopArtefacts.IsValidIndex(ItemIndex) || Game->Money < Price)
	{
		UGameplayStatics::PlaySound2D(this, FailSound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
		return;
	}
	UGameplayStatics::PlaySound2D(this, SuccessSound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
	Game->MoneySubtract(Price);
	FSFShopItem& Item = Game->ShopArtefacts[ItemIndex];
	Item.Acheter = true;
	if (Item.NomDuBP)
	{
		GetWorld()->SpawnActor<AActor>(Item.NomDuBP, SpawnLocation, FRotator::ZeroRotator);
	}
}
