// SpellForge - fonctions utilitaires partagées par les classes joueur (sf-02).

#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"

class APawn;
struct FGameplayTag;

/** Aides internes au système joueur : point de vue, trace et lecture de valeurs par niveau d'amélioration. */
namespace SFPlayer
{
	/**
	 * Valeur d'une statistique pour un niveau d'amélioration.
	 * @param ValuesByLevel  Valeurs indexées par niveau (index 0 = sans amélioration).
	 * @param Level          Niveau actuel ; au-delà du tableau, la dernière valeur est gardée.
	 * @param Fallback       Valeur renvoyée si le tableau est vide.
	 * @return Valeur correspondant au niveau.
	 */
	SPELLFORGE_API float ValueForLevel(const TArray<float>& ValuesByLevel, int32 Level, float Fallback);

	/**
	 * Niveau d'une amélioration, lu dans USFProgressionSubsystem.
	 * @param Context     Objet rattaché au monde de jeu.
	 * @param UpgradeTag  Tag de l'amélioration (Upgrade.*).
	 * @return Niveau, ou 0 sans GameInstance.
	 */
	SPELLFORGE_API int32 GetUpgradeLevel(const UObject* Context, const FGameplayTag& UpgradeTag);

	/**
	 * Point de vue d'un pion : celui de son contrôleur, sinon ses yeux.
	 * @param Pawn         Pion observé.
	 * @param OutLocation  Position de la vue.
	 * @param OutRotation  Orientation de la vue.
	 */
	SPELLFORGE_API void GetViewPoint(const APawn* Pawn, FVector& OutLocation, FRotator& OutRotation);

	/**
	 * Trace une ligne droit devant la vue du pion.
	 * @param Pawn          Pion à l'origine de la trace (toujours ignoré).
	 * @param Range         Portée en cm.
	 * @param Channel       Canal de trace.
	 * @param IgnoredActor  Acteur supplémentaire à ignorer (objet tenu), peut être nul.
	 * @param OutHit        Résultat de la trace.
	 * @return true si quelque chose est touché.
	 */
	SPELLFORGE_API bool TraceFromView(const APawn* Pawn, float Range, ECollisionChannel Channel, const AActor* IgnoredActor, FHitResult& OutHit);
}
