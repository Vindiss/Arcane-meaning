// SpellForge - sons et classes sonores du feedback (sf-08).

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "UI/SFUITypes.h"
#include "SFFeedbackSettings.generated.h"

class USoundBase;
class USoundClass;
class USFBurnOverlayWidget;

/** Réglages du feedback, dans Project Settings > Game > SpellForge Feedback. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "SpellForge Feedback"))
class SPELLFORGE_API USFFeedbackSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Constructeur : catégorie « Game » et sons par défaut tirés des assets existants. */
	USFFeedbackSettings();

	/**
	 * Son associé à une action.
	 * @param Cue  Action.
	 * @return Référence du son (peut être vide : rien n'est joué).
	 */
	const TSoftObjectPtr<USoundBase>& GetSound(ESFFeedbackCue Cue) const;

	/** Son d'extraction d'une géode. */
	UPROPERTY(Config, EditAnywhere, Category = "SpellForge|Feedback")
	TSoftObjectPtr<USoundBase> ExtractionSound;

	/** Son de prise d'un objet. */
	UPROPERTY(Config, EditAnywhere, Category = "SpellForge|Feedback")
	TSoftObjectPtr<USoundBase> GrabSound;

	/** Son de placement d'une construction. */
	UPROPERTY(Config, EditAnywhere, Category = "SpellForge|Feedback")
	TSoftObjectPtr<USoundBase> PlacementSound;

	/** Son de vente. */
	UPROPERTY(Config, EditAnywhere, Category = "SpellForge|Feedback")
	TSoftObjectPtr<USoundBase> SaleSound;

	/** Son de déplacement de l'ascenseur. */
	UPROPERTY(Config, EditAnywhere, Category = "SpellForge|Feedback")
	TSoftObjectPtr<USoundBase> ElevatorSound;

	/** Widget de brûlure ; un Blueprint enfant permet de régler couleur, opacités et épaisseurs. */
	UPROPERTY(Config, EditAnywhere, Category = "SpellForge|Feedback")
	TSoftClassPtr<USFBurnOverlayWidget> BurnOverlayClass;

	/** Classe sonore pilotée par le volume SFX (classe par défaut du moteur). */
	UPROPERTY(Config, EditAnywhere, Category = "SpellForge|Feedback")
	TSoftObjectPtr<USoundClass> SfxSoundClass;

	/** Classe sonore pilotée par le volume musique ; ne doit pas être une enfant de la classe SFX. */
	UPROPERTY(Config, EditAnywhere, Category = "SpellForge|Feedback")
	TSoftObjectPtr<USoundClass> MusicSoundClass;
};
