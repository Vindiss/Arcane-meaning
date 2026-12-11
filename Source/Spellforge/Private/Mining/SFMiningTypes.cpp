// SpellForge - minage (sf-03) : couches d'un gisement.

#include "Mining/SFMiningTypes.h"

#include "Core/SFCoreTypes.h"

int32 FSFDepositLayer::RollPurity() const
{
	const int32 Low = FSFOreInstance::ClampPurity(FMath::Min(MinPurity, MaxPurity));
	const int32 High = FSFOreInstance::ClampPurity(FMath::Max(MinPurity, MaxPurity));
	return FMath::RandRange(Low, High);
}

int32 FSFDepositLayer::FindIndexForHealthRatio(const TArray<FSFDepositLayer>& Layers, float HealthRatio)
{
	for (int32 Index = 0; Index < Layers.Num(); ++Index)
	{
		if (HealthRatio >= Layers[Index].MinHealthRatio)
		{
			return Index;
		}
	}
	return Layers.Num() - 1; // INDEX_NONE (-1) si la liste est vide.
}
