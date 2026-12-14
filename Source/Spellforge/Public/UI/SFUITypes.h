// SpellForge - types communs de l'interface et du feedback (sf-08).

#pragma once

#include "CoreMinimal.h"
#include "SFUITypes.generated.h"

/** Sons de feedback joués par USFFeedbackSubsystem. */
UENUM(BlueprintType)
enum class ESFFeedbackCue : uint8
{
	/** Une géode sort d'un gisement. */
	Extraction,
	/** Le joueur saisit un objet. */
	Grab,
	/** Un objet de construction est posé. */
	Placement,
	/** Des minerais sont vendus. */
	Sale,
	/** L'ascenseur se déplace. */
	Elevator
};

/** Intensité de l'effet écran de brûlure (GDD §6, chaleur). */
UENUM(BlueprintType)
enum class ESFBurnLevel : uint8
{
	/** Aucun effet. */
	None,
	/** Contact avec une source de chaleur : effet léger. */
	Contact,
	/** Le joueur marche sur la source : effet fort. */
	Standing
};

/** Regroupe les unités vendues au même moment en un seul gain (un seul son, un seul affichage). */
struct SPELLFORGE_API FSFSaleBatch
{
	/**
	 * Ajoute une vente au lot en cours, ou ouvre un nouveau lot si le précédent est trop ancien.
	 * @param Value   Argent obtenu pour l'unité.
	 * @param Now     Heure de la vente, en secondes.
	 * @param Window  Durée pendant laquelle un lot reste ouvert, en secondes.
	 * @return true si un nouveau lot vient d'être ouvert.
	 */
	bool Add(int64 Value, double Now, double Window)
	{
		const bool bNewBatch = Now - LastTime > Window;
		Total = bNewBatch ? Value : Total + Value;
		LastTime = Now;
		return bNewBatch;
	}

	/** Ferme le lot : la prochaine vente en ouvrira un nouveau. */
	void Reset()
	{
		Total = 0;
		LastTime = -1.0e9;
	}

	/** Somme des ventes du lot en cours. */
	int64 Total = 0;

	/** Heure de la dernière vente ajoutée. */
	double LastTime = -1.0e9;
};
