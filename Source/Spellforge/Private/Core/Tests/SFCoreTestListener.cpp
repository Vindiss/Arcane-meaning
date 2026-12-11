// SpellForge - objets d'aide aux tests d'automatisation du socle (sf-01-core).

#include "SFCoreTestListener.h"
#include "Core/SFProgressionSubsystem.h"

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

	if (ReentrantTarget && ReentrantCallsLeft > 0)
	{
		--ReentrantCallsLeft;

		// Modifie la table des objectifs pendant la diffusion : invaliderait une itération en cours.
		FSFDeliveryObjective Extra;
		Extra.OreType = ReentrantOre.OreType;
		Extra.Quantity = 100;
		ReentrantTarget->RegisterObjective(*FString::Printf(TEXT("Test_Reentrant_%d"), ReentrantCallsLeft), Extra);
		ReentrantTarget->RegisterDelivery(ReentrantOre);
	}
}

void USFCoreTestListener::HandleUpgradeChanged(FGameplayTag UpgradeTag, int32 NewLevel)
{
	++UpgradeChangedCount;
	ReceivedUpgradeLevels.Add(UpgradeTag, NewLevel);
}
