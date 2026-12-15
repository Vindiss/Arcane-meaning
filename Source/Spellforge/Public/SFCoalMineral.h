// Charbon (ancienne logique de BP_Mineral_Coal).
#pragma once

#include "CoreMinimal.h"
#include "SFMineralBase.h"
#include "SFCoalMineral.generated.h"

UCLASS()
class SPELLFORGE_API ASFCoalMineral : public ASFMineralBase
{
	GENERATED_BODY()

protected:
	/** Event : décalage de prise en main du charbon. */
	virtual void BeginPlay() override;
};
