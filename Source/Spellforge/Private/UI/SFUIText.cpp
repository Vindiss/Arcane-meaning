// SpellForge - textes de l'interface (sf-08).

#include "UI/SFUIText.h"

#include "Internationalization/StringTableRegistry.h"

namespace
{
	/** Identifiant de la String Table de l'interface. */
	const TCHAR* UITableId = TEXT("SFUI");

	/**
	 * Crée la String Table si elle n'existe pas encore. Les macros LOCTABLE_* sont lues directement
	 * par le « Gather Text » du Localization Dashboard : aucune donnée à copier à la main.
	 */
	void EnsureUITable()
	{
		if (FStringTableRegistry::Get().FindStringTable(UITableId).IsValid())
		{
			return;
		}

		LOCTABLE_NEW("SFUI", "SFUI");
		LOCTABLE_SETSTRING("SFUI", "HUD.Money", "{0} $");
		LOCTABLE_SETSTRING("SFUI", "HUD.Gain", "+{0} $");
		LOCTABLE_SETSTRING("SFUI", "Menu.Play", "Lancer");
		LOCTABLE_SETSTRING("SFUI", "Menu.Options", "Options");
		LOCTABLE_SETSTRING("SFUI", "Menu.Quit", "Quitter");
		LOCTABLE_SETSTRING("SFUI", "Pause.Resume", "Reprendre");
		LOCTABLE_SETSTRING("SFUI", "Pause.Save", "Sauvegarder");
		LOCTABLE_SETSTRING("SFUI", "Pause.MainMenu", "Menu principal");
		LOCTABLE_SETSTRING("SFUI", "Pause.Saved", "Partie sauvegardée");
		LOCTABLE_SETSTRING("SFUI", "Pause.SaveFailed", "Échec de la sauvegarde");
		LOCTABLE_SETSTRING("SFUI", "Options.Title", "Options");
		LOCTABLE_SETSTRING("SFUI", "Options.Sensitivity", "Sensibilité de la souris");
		LOCTABLE_SETSTRING("SFUI", "Options.FOV", "Champ de vision");
		LOCTABLE_SETSTRING("SFUI", "Options.Music", "Volume de la musique");
		LOCTABLE_SETSTRING("SFUI", "Options.Sfx", "Volume des effets sonores");
		LOCTABLE_SETSTRING("SFUI", "Options.Language", "Langue");
		LOCTABLE_SETSTRING("SFUI", "Options.Quality", "Qualité graphique");
		LOCTABLE_SETSTRING("SFUI", "Options.ReducedEffects", "Réduction des effets");
		LOCTABLE_SETSTRING("SFUI", "Options.Back", "Retour");
		LOCTABLE_SETSTRING("SFUI", "Slots.Title", "Choisir une sauvegarde");
		LOCTABLE_SETSTRING("SFUI", "Slots.NewGame", "Nouvelle partie");
		LOCTABLE_SETSTRING("SFUI", "Slots.Unreadable", "Sauvegarde illisible");
		LOCTABLE_SETSTRING("SFUI", "Slots.Number", "Partie {0}");
		LOCTABLE_SETSTRING("SFUI", "Slots.Money", "{0} $ en poche · {1} $ gagnés");
		LOCTABLE_SETSTRING("SFUI", "Slots.Time", "Temps de jeu : {0} h {1} min · {2}");
		LOCTABLE_SETSTRING("SFUI", "Slots.Delete", "Effacer");
		LOCTABLE_SETSTRING("SFUI", "Slots.ConfirmDelete", "Confirmer ?");
		LOCTABLE_SETSTRING("SFUI", "Quality.Low", "Basse");
		LOCTABLE_SETSTRING("SFUI", "Quality.Medium", "Moyenne");
		LOCTABLE_SETSTRING("SFUI", "Quality.High", "Haute");
		LOCTABLE_SETSTRING("SFUI", "Quality.Epic", "Épique");
	}
}

FText SFUIText::Get(const TCHAR* Key)
{
	EnsureUITable();
	return FText::FromStringTable(UITableId, Key);
}

FText SFUIText::FormatMoney(int64 Money)
{
	return FText::Format(Get(TEXT("HUD.Money")), FText::AsNumber(Money));
}

FText SFUIText::FormatGain(int64 Value)
{
	return FText::Format(Get(TEXT("HUD.Gain")), FText::AsNumber(Value));
}
