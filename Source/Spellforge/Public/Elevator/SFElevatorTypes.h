// SpellForge - ascenseur (sf-04) : types propres à l'ascenseur.

#pragma once

#include "CoreMinimal.h"
#include "SFElevatorTypes.generated.h"

/** Ce que produit un levier d'étage quand on l'actionne, selon la situation de l'ascenseur. */
UENUM(BlueprintType)
enum class ESFElevatorLeverAction : uint8
{
	/** L'ascenseur est ici, à l'arrêt : il part vers la surface. */
	Depart			UMETA(DisplayName = "Départ"),
	/** L'ascenseur est à l'arrêt ailleurs : il vient immédiatement. */
	Call			UMETA(DisplayName = "Appel"),
	/** L'ascenseur est occupé : l'appel est mémorisé. */
	QueueCall		UMETA(DisplayName = "Appel mémorisé"),
	/** L'ascenseur est déjà en route vers cet étage : rien à faire. */
	Arriving		UMETA(DisplayName = "En approche"),
	/** L'appel de cet étage est déjà en attente : rien à faire. */
	AlreadyQueued	UMETA(DisplayName = "Déjà appelé"),
	/** Étage verrouillé ou niveau mal configuré : rien à faire. */
	Unavailable		UMETA(DisplayName = "Indisponible")
};
