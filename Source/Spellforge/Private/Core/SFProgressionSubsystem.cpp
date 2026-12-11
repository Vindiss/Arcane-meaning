// SpellForge - contrat partagé (sf-01-core) : progression.

#include "Core/SFProgressionSubsystem.h"
#include "Core/SFCoreSettings.h"
#include "Core/SFDataTableRows.h"
#include "Core/SFSaveGame.h"
#include "Engine/DataTable.h"

void USFProgressionSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (const UDataTable* Table = GetDefault<USFCoreSettings>()->ShopItemsTable.LoadSynchronous())
	{
		RegisterObjectivesFromTable(Table);
	}
}

void USFProgressionSubsystem::RegisterObjective(FName ItemId, const FSFDeliveryObjective& Objective)
{
	if (ItemId.IsNone())
	{
		return;
	}

	Objectives.Add(ItemId, Objective);
	if (!Objective.RequiresDelivery())
	{
		UnlockedItems.Add(ItemId);
	}
}

int32 USFProgressionSubsystem::RegisterObjectivesFromTable(const UDataTable* ShopItemsTable)
{
	if (!ShopItemsTable || ShopItemsTable->GetRowStruct() != FSFShopItemRow::StaticStruct())
	{
		return 0;
	}

	int32 Count = 0;
	ShopItemsTable->ForeachRow<FSFShopItemRow>(TEXT("USFProgressionSubsystem::RegisterObjectivesFromTable"),
		[this, &Count](const FName& RowName, const FSFShopItemRow& Row)
		{
			RegisterObjective(Row.GetEffectiveItemId(RowName), Row.UnlockObjective);
			++Count;
		});
	return Count;
}

int32 USFProgressionSubsystem::RegisterDelivery(const FSFOreInstance& Ore)
{
	if (!Ore.IsValid())
	{
		return 0;
	}

	/** Avancement à diffuser une fois la boucle terminée. */
	struct FProgressEvent
	{
		FName ItemId;
		int32 Delivered;
		int32 Required;
	};
	TArray<FProgressEvent> ProgressEvents;
	TArray<FName> NewlyUnlocked;

	// 1. Mise à jour de l'état, sans aucune diffusion : un écouteur ne peut pas invalider l'itération.
	for (TPair<FName, FSFDeliveryObjective>& Pair : Objectives)
	{
		const FName ItemId = Pair.Key;
		const FSFDeliveryObjective& Objective = Pair.Value;

		if (UnlockedItems.Contains(ItemId) || !Objective.IsSatisfiedBy(Ore))
		{
			continue;
		}

		const int32 Delivered = ++ObjectiveProgress.FindOrAdd(ItemId);
		ProgressEvents.Add({ ItemId, Delivered, Objective.Quantity });

		if (Delivered >= Objective.Quantity)
		{
			NewlyUnlocked.Add(ItemId);
		}
	}

	// 2. Diffusions, sur des copies : les écouteurs peuvent rappeler RegisterDelivery ou RegisterObjective.
	for (const FProgressEvent& Event : ProgressEvents)
	{
		OnObjectiveProgressChanged.Broadcast(Event.ItemId, Event.Delivered, Event.Required);
	}
	for (const FName& ItemId : NewlyUnlocked)
	{
		UnlockItem(ItemId);
	}

	return ProgressEvents.Num();
}

int32 USFProgressionSubsystem::GetObjectiveProgress(FName ItemId) const
{
	const int32* Delivered = ObjectiveProgress.Find(ItemId);
	return Delivered ? *Delivered : 0;
}

bool USFProgressionSubsystem::GetObjective(FName ItemId, FSFDeliveryObjective& OutObjective) const
{
	if (const FSFDeliveryObjective* Objective = Objectives.Find(ItemId))
	{
		OutObjective = *Objective;
		return true;
	}
	return false;
}

bool USFProgressionSubsystem::IsItemUnlocked(FName ItemId) const
{
	return UnlockedItems.Contains(ItemId);
}

void USFProgressionSubsystem::UnlockItem(FName ItemId)
{
	if (ItemId.IsNone())
	{
		return;
	}

	bool bAlreadyUnlocked = false;
	UnlockedItems.Add(ItemId, &bAlreadyUnlocked);
	if (!bAlreadyUnlocked)
	{
		OnItemUnlocked.Broadcast(ItemId);
	}
}

int32 USFProgressionSubsystem::RegisterPurchase(FName ItemId)
{
	if (ItemId.IsNone())
	{
		return 0;
	}
	return ++PurchaseCounts.FindOrAdd(ItemId);
}

int32 USFProgressionSubsystem::GetPurchaseCount(FName ItemId) const
{
	const int32* Count = PurchaseCounts.Find(ItemId);
	return Count ? *Count : 0;
}

int32 USFProgressionSubsystem::GetUpgradeLevel(FGameplayTag UpgradeTag) const
{
	const int32* Level = UpgradeLevels.Find(UpgradeTag);
	return Level ? *Level : 0;
}

void USFProgressionSubsystem::SetUpgradeLevel(FGameplayTag UpgradeTag, int32 NewLevel)
{
	if (!UpgradeTag.IsValid())
	{
		return;
	}

	NewLevel = FMath::Max(0, NewLevel);
	if (GetUpgradeLevel(UpgradeTag) == NewLevel)
	{
		return;
	}

	UpgradeLevels.Add(UpgradeTag, NewLevel);
	OnUpgradeChanged.Broadcast(UpgradeTag, NewLevel);
}

void USFProgressionSubsystem::WriteToSave_Implementation(USFSaveGame* SaveGame)
{
	if (SaveGame)
	{
		SaveGame->ObjectiveProgress = ObjectiveProgress;
		SaveGame->UnlockedItems = UnlockedItems;
		SaveGame->PurchaseCounts = PurchaseCounts;
		SaveGame->UpgradeLevels = UpgradeLevels;
	}
}

void USFProgressionSubsystem::ReadFromSave_Implementation(const USFSaveGame* SaveGame)
{
	if (!SaveGame)
	{
		return;
	}

	ObjectiveProgress = SaveGame->ObjectiveProgress;
	PurchaseCounts = SaveGame->PurchaseCounts;

	// Les articles sans livraison restent débloqués d'office, même s'ils sont absents de la sauvegarde.
	UnlockedItems = SaveGame->UnlockedItems;
	for (const TPair<FName, FSFDeliveryObjective>& Pair : Objectives)
	{
		if (!Pair.Value.RequiresDelivery())
		{
			UnlockedItems.Add(Pair.Key);
		}
	}

	// Remplace les niveaux et signale chaque différence (y compris les améliorations retombées à 0).
	const TMap<FGameplayTag, int32> PreviousLevels = UpgradeLevels;
	UpgradeLevels = SaveGame->UpgradeLevels;

	TSet<FGameplayTag> AllTags;
	PreviousLevels.GetKeys(AllTags);
	for (const TPair<FGameplayTag, int32>& Pair : UpgradeLevels)
	{
		AllTags.Add(Pair.Key);
	}
	for (const FGameplayTag& Tag : AllTags)
	{
		const int32* Before = PreviousLevels.Find(Tag);
		const int32 NewLevel = GetUpgradeLevel(Tag);
		if ((Before ? *Before : 0) != NewLevel)
		{
			OnUpgradeChanged.Broadcast(Tag, NewLevel);
		}
	}
}
