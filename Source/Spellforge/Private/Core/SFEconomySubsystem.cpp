// SpellForge - contrat partagé (sf-01-core) : économie.

#include "Core/SFEconomySubsystem.h"
#include "Core/SFCoreSettings.h"
#include "Core/SFDataTableRows.h"
#include "Core/SFSaveGame.h"
#include "Curves/CurveFloat.h"
#include "Engine/DataTable.h"

void USFEconomySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	const USFCoreSettings* Settings = GetDefault<USFCoreSettings>();
	CachedOresTable = Settings->OresTable.LoadSynchronous();
	CachedPurityCurve = Settings->PurityMultiplierCurve.LoadSynchronous();
}

bool USFEconomySubsystem::CanAfford(int64 Amount) const
{
	return Amount >= 0 && Money >= Amount;
}

void USFEconomySubsystem::AddMoney(int64 Amount)
{
	if (Amount <= 0)
	{
		return;
	}

	TotalMoneyEarned += Amount;
	SetMoneyInternal(Money + Amount);
}

bool USFEconomySubsystem::TrySpend(int64 Amount)
{
	if (!CanAfford(Amount))
	{
		return false;
	}

	SetMoneyInternal(Money - Amount);
	return true;
}

int64 USFEconomySubsystem::ComputeSellValue(const FSFOreInstance& Ore) const
{
	if (!Ore.IsValid())
	{
		return 0;
	}

	const USFCoreSettings* Settings = GetDefault<USFCoreSettings>();

	const UDataTable* Table = (CachedOresTable || bSellValueSourcesOverridden) ? CachedOresTable.Get() : Settings->OresTable.LoadSynchronous();
	if (!Table)
	{
		return 0;
	}

	const FSFOreDefinition* Definition = Table->FindRow<FSFOreDefinition>(Ore.OreType.GetTagName(), TEXT("USFEconomySubsystem::ComputeSellValue"), /*bWarnIfRowMissing*/ false);
	if (!Definition)
	{
		return 0;
	}

	const UCurveFloat* PurityCurve = (CachedPurityCurve || bSellValueSourcesOverridden) ? CachedPurityCurve.Get() : Settings->PurityMultiplierCurve.LoadSynchronous();
	const double PurityFactor = PurityCurve ? PurityCurve->GetFloatValue(static_cast<float>(Ore.GetClampedPurity())) : 1.0;
	const double ShinyFactor = Ore.bShiny ? Settings->ShinyMultiplier : 1.0;

	const double Value = static_cast<double>(Definition->BasePrice) * PurityFactor * ShinyFactor;
	return FMath::Max<int64>(0, FMath::RoundToInt64(Value));
}

void USFEconomySubsystem::SetSellValueSources(UDataTable* OresTable, UCurveFloat* PurityCurve)
{
	CachedOresTable = OresTable;
	CachedPurityCurve = PurityCurve;
	bSellValueSourcesOverridden = true;
}

void USFEconomySubsystem::WriteToSave_Implementation(USFSaveGame* SaveGame)
{
	if (SaveGame)
	{
		SaveGame->Money = Money;
		SaveGame->TotalMoneyEarned = TotalMoneyEarned;
	}
}

void USFEconomySubsystem::ReadFromSave_Implementation(const USFSaveGame* SaveGame)
{
	if (SaveGame)
	{
		TotalMoneyEarned = SaveGame->TotalMoneyEarned;
		SetMoneyInternal(SaveGame->Money);
	}
}

void USFEconomySubsystem::SetMoneyInternal(int64 NewMoney)
{
	const int64 Delta = NewMoney - Money;
	Money = NewMoney;
	if (Delta != 0)
	{
		OnMoneyChanged.Broadcast(Money, Delta);
	}
}
