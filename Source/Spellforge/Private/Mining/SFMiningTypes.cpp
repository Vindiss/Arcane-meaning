// SpellForge - minage (sf-03) : logique de la réserve d'un gisement.

#include "Mining/SFMiningTypes.h"

#include "Core/SFCoreTypes.h"

int32 FSFDepositLayer::RollPurity() const
{
	const int32 Low = FSFOreInstance::ClampPurity(FMath::Min(MinPurity, MaxPurity));
	const int32 High = FSFOreInstance::ClampPurity(FMath::Max(MinPurity, MaxPurity));
	return FMath::RandRange(Low, High);
}

int32 FSFDepositReserveConfig::GetCapacity() const
{
	int32 Capacity = 0;
	for (const FSFDepositLayer& Layer : Layers)
	{
		Capacity += FMath::Max(0, Layer.Quantity);
	}
	return Capacity;
}

int32 FSFDepositReserve::GetRemaining(const FSFDepositReserveConfig& Config) const
{
	return FMath::Max(0, Config.GetCapacity() - ConsumedUnits);
}

bool FSFDepositReserve::IsEmpty(const FSFDepositReserveConfig& Config) const
{
	return GetRemaining(Config) == 0;
}

int32 FSFDepositReserve::GetCurrentLayerIndex(const FSFDepositReserveConfig& Config) const
{
	int32 UnitsBefore = 0;
	for (int32 Index = 0; Index < Config.Layers.Num(); ++Index)
	{
		UnitsBefore += FMath::Max(0, Config.Layers[Index].Quantity);
		if (ConsumedUnits < UnitsBefore)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

bool FSFDepositReserve::ConsumeUnit(const FSFDepositReserveConfig& Config)
{
	if (IsEmpty(Config))
	{
		return false;
	}

	++ConsumedUnits;

	// En reformation d'un bloc, le délai part de l'épuisement.
	if (Config.RechargeMode == ESFDepositRechargeMode::Reformation && IsEmpty(Config))
	{
		RechargeElapsed = 0.f;
	}
	return true;
}

bool FSFDepositReserve::IsRecharging(const FSFDepositReserveConfig& Config) const
{
	if (Config.RechargeMode == ESFDepositRechargeMode::Continuous)
	{
		return ConsumedUnits > 0 && Config.RegenInterval > 0.f;
	}
	return ConsumedUnits > 0 && IsEmpty(Config) && Config.ReformationDelay > 0.f;
}

bool FSFDepositReserve::Advance(const FSFDepositReserveConfig& Config, float DeltaSeconds)
{
	if (DeltaSeconds <= 0.f || !IsRecharging(Config))
	{
		return false;
	}

	RechargeElapsed += DeltaSeconds;

	if (Config.RechargeMode == ESFDepositRechargeMode::Reformation)
	{
		if (RechargeElapsed < Config.ReformationDelay)
		{
			return false;
		}
		ConsumedUnits = 0;
		RechargeElapsed = 0.f;
		return true;
	}

	bool bRegained = false;
	while (ConsumedUnits > 0 && RechargeElapsed >= Config.RegenInterval)
	{
		RechargeElapsed -= Config.RegenInterval;
		--ConsumedUnits;
		bRegained = true;
	}
	if (ConsumedUnits == 0)
	{
		RechargeElapsed = 0.f;
	}
	return bRegained;
}
