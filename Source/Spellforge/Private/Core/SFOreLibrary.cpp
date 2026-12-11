// SpellForge - fonctions utilitaires partagées sur les minerais (sf-01-core).

#include "Core/SFOreLibrary.h"
#include "Core/SFCoreSettings.h"
#include "Engine/DataTable.h"

FSFOreInstance USFOreLibrary::MakeOreInstance(FGameplayTag OreType, int32 Purity, bool bShiny, float Temperature)
{
	return FSFOreInstance(OreType, Purity, bShiny, Temperature);
}

int32 USFOreLibrary::ClampPurity(int32 Purity)
{
	return FSFOreInstance::ClampPurity(Purity);
}

bool USFOreLibrary::DoesOreMeetObjective(const FSFOreInstance& Ore, const FSFDeliveryObjective& Objective)
{
	return Objective.IsSatisfiedBy(Ore);
}

bool USFOreLibrary::GetOreDefinition(FGameplayTag OreType, FSFOreDefinition& OutDefinition)
{
	if (!OreType.IsValid())
	{
		return false;
	}

	const UDataTable* Table = GetDefault<USFCoreSettings>()->OresTable.LoadSynchronous();
	if (!Table)
	{
		return false;
	}

	if (const FSFOreDefinition* Row = Table->FindRow<FSFOreDefinition>(OreType.GetTagName(), TEXT("USFOreLibrary::GetOreDefinition"), /*bWarnIfRowMissing*/ false))
	{
		OutDefinition = *Row;
		return true;
	}
	return false;
}

int64 USFOreLibrary::ComputeShopItemPrice(const FSFShopItemRow& ShopItem, int32 PurchaseCount)
{
	return ShopItem.ComputePrice(PurchaseCount);
}
