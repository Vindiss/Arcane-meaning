// SpellForge - écouteur de délégués pour les tests d'automatisation du socle (sf-01-core).

#include "SFCoreTestListener.h"

void USFCoreTestListener::HandleMoneyChanged(int64 NewMoney, int64 Delta)
{
	++MoneyChangedCount;
	LastNewMoney = NewMoney;
	LastDelta = Delta;
}

void USFCoreTestListener::HandleItemUnlocked(FName ItemId)
{
	UnlockedItems.Add(ItemId);
}

void USFCoreTestListener::HandleObjectiveProgressChanged(FName ItemId, int32 Delivered, int32 Required)
{
	++ProgressChangedCount;
	LastDelivered = Delivered;
	LastRequired = Required;
}
