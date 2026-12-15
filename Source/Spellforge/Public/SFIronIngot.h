// Lingot de fer (ancienne logique de BP_Iron_Ingot).
#pragma once

#include "CoreMinimal.h"
#include "SFIngotBase.h"
#include "SFIronIngot.generated.h"

UCLASS()
class SPELLFORGE_API ASFIronIngot : public ASFIngotBase
{
	GENERATED_BODY()

public:
	/** Event : le lingot de fer est agrandi à la construction. */
	virtual void OnConstruction(const FTransform& Transform) override;
};
