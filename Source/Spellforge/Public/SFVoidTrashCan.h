// Poubelle du néant (ancienne logique de BP_VoidTrashCan).
#pragma once

#include "CoreMinimal.h"
#include "SFBuildBase.h"
#include "SFVoidTrashCan.generated.h"

UCLASS()
class SPELLFORGE_API ASFVoidTrashCan : public ASFBuildBase
{
	GENERATED_BODY()

public:
	/** Event : met à jour le trou noir quand l'état change. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : initialise le trou noir. */
	virtual void BeginPlay() override;

private:
	/** Affiche ou cache le trou noir et sa lumière. */
	void UpdateVoidEffects();
};
