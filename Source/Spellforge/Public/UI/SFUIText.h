// SpellForge - textes de l'interface, tirés d'une String Table (sf-08).

#pragma once

#include "CoreMinimal.h"

/** Accès aux textes de l'interface. La langue source est le français ; l'anglais vient du fichier .po. */
namespace SFUIText
{
	/**
	 * Texte localisé d'une clé. Crée la String Table au premier appel.
	 * @param Key  Clé de la table « SFUI » (ex. « Menu.Play »).
	 * @return Texte dans la langue courante.
	 */
	SPELLFORGE_API FText Get(const TCHAR* Key);

	/**
	 * Met un montant au format monétaire de la langue courante.
	 * @param Money  Montant.
	 * @return Texte du type « 1 250 $ ».
	 */
	SPELLFORGE_API FText FormatMoney(int64 Money);

	/**
	 * Met un gain au format affiché après une vente.
	 * @param Value  Montant gagné.
	 * @return Texte du type « +250 $ ».
	 */
	SPELLFORGE_API FText FormatGain(int64 Value);
}
