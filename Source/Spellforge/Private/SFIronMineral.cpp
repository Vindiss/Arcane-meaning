#include "SFIronMineral.h"

/** Event : le fer peut fondre. */
void ASFIronMineral::BeginPlay()
{
	Super::BeginPlay();
	LocationOffset = FVector(0.f, 0.f, 10.f);
	bMeltable = true;
}
