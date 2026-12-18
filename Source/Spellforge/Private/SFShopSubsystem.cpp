#include "SFShopSubsystem.h"

/** Ajoute des minerais livrés au total cumulé du type, puis prévient les emplacements. */
void USFShopSubsystem::RegisterDelivery(FName OreType, int32 Amount)
{
	if (Amount <= 0)
	{
		return;
	}
	int32& Total = Delivered.FindOrAdd(OreType);
	Total += Amount;
	OnOreDelivered.Broadcast(OreType, Total);
}

/** Total cumulé de minerais livrés pour ce type. */
int32 USFShopSubsystem::GetDelivered(FName OreType) const
{
	const int32* Total = Delivered.Find(OreType);
	return Total ? *Total : 0;
}

/** Vrai si l'emplacement a déjà été débloqué. */
bool USFShopSubsystem::IsSlotUnlocked(FName SlotId) const
{
	return UnlockedSlots.Contains(SlotId);
}

/** Mémorise l'emplacement comme débloqué et prévient les écouteurs (signal près du parchemin). */
void USFShopSubsystem::MarkSlotUnlocked(FName SlotId, bool bBroadcast)
{
	UnlockedSlots.Add(SlotId);
	if (bBroadcast)
	{
		OnSlotUnlocked.Broadcast(SlotId);
	}
}

/** Vrai si la potion a déjà été achetée (achat unique). */
bool USFShopSubsystem::IsUpgradeBought(FName UpgradeId) const
{
	return BoughtUpgrades.Contains(UpgradeId);
}

/** Mémorise la potion comme achetée et prévient le jeu. */
void USFShopSubsystem::MarkUpgradeBought(FName UpgradeId)
{
	BoughtUpgrades.Add(UpgradeId);
	OnUpgradeBought.Broadcast(UpgradeId);
}
