// Choix d'une variante de son, sans jamais rejouer la même deux fois de suite.
#pragma once

#include "CoreMinimal.h"
#include "Sound/SoundBase.h"

/** Renvoie un son au hasard, différent du précédent. Last garde le numéro joué ; renvoie nullptr si la liste est vide. */
inline USoundBase* SFPickSound(const TArray<TObjectPtr<USoundBase>>& Variants, int32& Last)
{
	const int32 Count = Variants.Num();
	if (Count == 0)
	{
		return nullptr;
	}
	int32 Index = FMath::RandHelper(Count);
	if (Index == Last && Count > 1)
	{
		Index = (Index + FMath::RandRange(1, Count - 1)) % Count;
	}
	Last = Index;
	return Variants[Index];
}
