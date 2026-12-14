// SpellForge - boutique (sf-05) : règles d'achat.

#include "Shop/SFShopLibrary.h"
#include "Core/SFProgressionSubsystem.h"
#include "Engine/DataTable.h"

ESFShopOfferState USFShopLibrary::GetOfferState(const FSFShopItemRow& Row, FName ItemId, const USFProgressionSubsystem* Progression)
{
	if (!Progression || ItemId.IsNone())
	{
		return ESFShopOfferState::Unavailable;
	}

	// Une amélioration sans niveau, ou un article sans amélioration ni classe, ferait payer pour rien.
	if (Row.GrantsUpgrade() ? Row.GrantedUpgradeLevel <= 0 : Row.ItemClass.IsNull())
	{
		return ESFShopOfferState::Unavailable;
	}

	if (Row.GrantsUpgrade()
		&& (Progression->GetPurchaseCount(ItemId) > 0 || Progression->GetUpgradeLevel(Row.GrantedUpgradeTag) >= Row.GrantedUpgradeLevel))
	{
		return ESFShopOfferState::SoldOut;
	}

	if (!Progression->IsItemUnlocked(ItemId))
	{
		return ESFShopOfferState::Locked;
	}

	if (Row.GrantsUpgrade() && Row.GrantedUpgradeLevel > Progression->GetUpgradeLevel(Row.GrantedUpgradeTag) + 1)
	{
		return ESFShopOfferState::NeedsPreviousLevel;
	}

	return ESFShopOfferState::Available;
}

bool USFShopLibrary::GetShopRow(const FDataTableRowHandle& Handle, FSFShopItemRow& OutRow, FName& OutItemId)
{
	if (!Handle.DataTable || Handle.DataTable->GetRowStruct() != FSFShopItemRow::StaticStruct())
	{
		return false;
	}

	const FSFShopItemRow* Row = Handle.DataTable->FindRow<FSFShopItemRow>(Handle.RowName, TEXT("USFShopLibrary::GetShopRow"), false);
	if (!Row)
	{
		return false;
	}

	OutRow = *Row;
	OutItemId = Row->GetEffectiveItemId(Handle.RowName);
	return true;
}
