// SpellForge - calculs de placement, sans dépendance au monde pour être testables (sf-06).

#pragma once

#include "CoreMinimal.h"

/** Calculs de grille, de rotation par pas et d'encombrement. */
namespace SFBuildMath
{
	/**
	 * Arrondit un angle au multiple du pas le plus proche.
	 * @param Angle  Angle en degrés.
	 * @param Step   Pas en degrés ; <= 0 : angle inchangé.
	 * @return Angle arrondi, ramené dans ]-180, 180].
	 */
	SPELLFORGE_API float SnapAngle(float Angle, float Step);

	/**
	 * Arrondit les trois angles d'une rotation au pas.
	 * @param Rotation  Rotation à arrondir.
	 * @param Step      Pas en degrés.
	 * @return Rotation arrondie.
	 */
	SPELLFORGE_API FRotator SnapRotator(const FRotator& Rotation, float Step);

	/**
	 * Demi-encombrement d'une boîte orientée le long d'une direction.
	 * @param Extent     Demi-dimensions de la boîte dans son repère.
	 * @param Rotation   Orientation de la boîte.
	 * @param Direction  Direction unitaire.
	 * @return Distance du centre à la face la plus avancée dans cette direction (cm).
	 */
	SPELLFORGE_API float SupportExtent(const FVector& Extent, const FQuat& Rotation, const FVector& Direction);

	/**
	 * Centre, sur un axe, d'un objet calé sur des cases : son emprise couvre un nombre entier de cases.
	 * @param Coord     Coordonnée visée, mesurée depuis l'origine de la grille.
	 * @param HalfSize  Demi-taille de l'objet sur cet axe.
	 * @param CellSize  Taille d'une case ; <= 0 : coordonnée inchangée.
	 * @return Coordonnée du centre de l'objet.
	 */
	SPELLFORGE_API float SnapToCells(float Coord, float HalfSize, float CellSize);

	/**
	 * Position du pivot d'un objet dont la boîte touche une surface sans la traverser.
	 * @param Contact    Point de la surface.
	 * @param Normal     Normale unitaire de la surface.
	 * @param Rotation   Orientation de l'objet.
	 * @param BoxCenter  Centre de la boîte relatif au pivot, dans le repère de l'objet.
	 * @param Extent     Demi-dimensions de la boîte.
	 * @return Position du pivot.
	 */
	SPELLFORGE_API FVector PivotAgainstSurface(
		const FVector& Contact, const FVector& Normal, const FQuat& Rotation, const FVector& BoxCenter, const FVector& Extent);
}
