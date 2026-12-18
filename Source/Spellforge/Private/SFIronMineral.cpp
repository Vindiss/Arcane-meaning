#include "SFIronMineral.h"

/** Event : le fer peut fondre. */
void ASFIronMineral::BeginPlay()
{
	Super::BeginPlay();
	LocationOffset = FVector(0.f, 0.f, 10.f);
	// Avec une ligne de DT_Minerals, c'est la table qui décide si le fer fond.
	if (MineralData.IsNull())
	{
		bMeltable = true;
	}
}
