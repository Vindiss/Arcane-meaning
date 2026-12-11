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

	int32 Credited = 0;
	TArray<FName> NewlyUnlocked;

	for (const TPair<FName, FSFDeliveryObjective>& Pair : Objectives)
	{
		const FName& ItemId = Pair.Key;
		const FSFDeliveryObjective& Objective = Pair.Value;

		if (UnlockedItems.Contains(ItemId) || !Objective.IsSatisfiedBy(Ore))
		{
			continue;
		}

		int32& Delivered = ObjectiveProgress.FindOrAdd(ItemId);
		++Delivered;
		++Credited;
		OnObjectiveProgressChanged.Broadcast(ItemId, Delivered, Objective.Quantity);

		if (Delivered >= Objective.Quantity)
		{
			NewlyUnlocked.Add(ItemId);
		}
	}

	// Déblocage hors de la boucle : un écouteur d'OnItemUnlocked peut rappeler RegisterObjective.
	for (const FName& ItemId : NewlyUnlocked)
	{
		UnlockItem(ItemId);
	}

	return Credited;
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
