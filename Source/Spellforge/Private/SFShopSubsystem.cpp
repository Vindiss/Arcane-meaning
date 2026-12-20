#include "SFShopSubsystem.h"

/** Quantité déjà livrée pour l'exigence (numéro Index) de l'objectif de cet emplacement. */
int32 USFShopSubsystem::GetRequirementProgress(FName SlotId, int32 Index) const
{
	const TArray<int32>* Progress = RequirementProgress.Find(SlotId);
	return (Progress && Progress->IsValidIndex(Index)) ? (*Progress)[Index] : 0;
}

/** Ajoute des géodes livrées à une exigence (plafonnée à Max), mémorise et prévient les écouteurs ; renvoie le total. */
int32 USFShopSubsystem::AddRequirementProgress(FName SlotId, int32 Index, int32 Amount, int32 Max)
{
	if (Index < 0 || Amount <= 0)
	{
		return GetRequirementProgress(SlotId, Index);
	}
	TArray<int32>& Progress = RequirementProgress.FindOrAdd(SlotId);
	if (Progress.Num() <= Index)
	{
		Progress.SetNumZeroed(Index + 1);
	}
	Progress[Index] = FMath::Min(Progress[Index] + Amount, FMath::Max(Max, 0));
	OnObjectiveProgress.Broadcast(SlotId);
	return Progress[Index];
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
