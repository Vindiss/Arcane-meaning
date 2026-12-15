// Minerai de fer (ancienne logique de BP_Mineral_Iron).
#pragma once

#include "CoreMinimal.h"
#include "SFMineralBase.h"
#include "SFIronMineral.generated.h"

UCLASS()
class SPELLFORGE_API ASFIronMineral : public ASFMineralBase
{
	GENERATED_BODY()

protected:
	/** Event : le fer peut fondre. */
	virtual void BeginPlay() override;
};
