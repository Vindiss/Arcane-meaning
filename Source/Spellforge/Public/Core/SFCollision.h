// SpellForge - contrat partagé (sf-01-core) : canaux et profils de collision déclarés dans Config/DefaultEngine.ini.

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"

/**
 * Noms C++ des canaux et profils de collision SpellForge.
 * Toujours passer par ces constantes plutôt que par ECC_GameTraceChannelN ou une chaîne en dur.
 */
namespace SFCollision
{
	/** Canal objet des objets saisissables (DefaultEngine.ini : ECC_GameTraceChannel2). */
	inline constexpr ECollisionChannel Channel_Grabbable = ECC_GameTraceChannel2;

	/** Canal objet des géodes et lingots (DefaultEngine.ini : ECC_GameTraceChannel3). */
	inline constexpr ECollisionChannel Channel_Ore = ECC_GameTraceChannel3;

	/** Profil d'une géode ou d'un lingot : bloque tout, détecté par SF_ElevatorCatch. */
	inline constexpr const TCHAR* Profile_Ore = TEXT("SF_Ore");

	/** Profil d'un objet physique saisissable : bloque tout. */
	inline constexpr const TCHAR* Profile_Grabbable = TEXT("SF_Grabbable");

	/** Profil du volume de détection de la cabine d'ascenseur : chevauche uniquement SF_Ore et SF_Grabbable. */
	inline constexpr const TCHAR* Profile_ElevatorCatch = TEXT("SF_ElevatorCatch");

	/** Profil de l'aperçu de construction : chevauche tout sauf Pawn, ignoré par Visibility et Camera. */
	inline constexpr const TCHAR* Profile_BuildPreview = TEXT("SF_BuildPreview");
}
