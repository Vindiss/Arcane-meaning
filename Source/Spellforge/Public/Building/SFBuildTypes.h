// SpellForge - types de la construction (sf-06).

#pragma once

#include "CoreMinimal.h"
#include "SFBuildTypes.generated.h"

/** Mode de construction (GDD §11.2). */
UENUM(BlueprintType)
enum class ESFBuildMode : uint8
{
	/** Placement libre devant le joueur, rotation par petits pas. */
	Free UMETA(DisplayName = "Libre"),
	/** Placement sur grille avec accroche, débloqué par Upgrade.Build.Grid. */
	Grid UMETA(DisplayName = "Grille")
};
