#include "SFCoalMineral.h"

/** Event : décalage de prise en main du charbon. */
void ASFCoalMineral::BeginPlay()
{
	Super::BeginPlay();
	LocationOffset = FVector(0.f, 0.f, 10.f);
}
