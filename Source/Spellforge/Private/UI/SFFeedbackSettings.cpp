// SpellForge - sons et classes sonores du feedback (sf-08).

#include "UI/SFFeedbackSettings.h"

#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "UI/SFBurnOverlayWidget.h"

USFFeedbackSettings::USFFeedbackSettings()
{
	CategoryName = TEXT("Game");
	BurnOverlayClass = USFBurnOverlayWidget::StaticClass();

	// Valeurs par défaut, remplaçables dans les réglages projet.
	auto Sound = [](const TCHAR* Path) { return TSoftObjectPtr<USoundBase>(FSoftObjectPath(Path)); };
	ExtractionSound = Sound(TEXT("/Game/Asset/Audio/Roblox/SFX_Rbx_Pop.SFX_Rbx_Pop"));
	GrabSound = Sound(TEXT("/Game/Asset/Audio/Roblox/SFX_Rbx_Pickup.SFX_Rbx_Pickup"));
	PlacementSound = Sound(TEXT("/Game/Asset/Sound/Outils/boulder-impact.boulder-impact"));
	SaleSound = Sound(TEXT("/Game/Asset/Sound/Ascenseur/money.money"));
	ElevatorSound = Sound(TEXT("/Game/Asset/Sound/Ascenseur/move_asc.move_asc"));
	SfxSoundClass = TSoftObjectPtr<USoundClass>(FSoftObjectPath(TEXT("/Engine/EngineSounds/Master.Master")));
}

const TSoftObjectPtr<USoundBase>& USFFeedbackSettings::GetSound(ESFFeedbackCue Cue) const
{
	switch (Cue)
	{
	case ESFFeedbackCue::Extraction: return ExtractionSound;
	case ESFFeedbackCue::Grab:       return GrabSound;
	case ESFFeedbackCue::Placement:  return PlacementSound;
	case ESFFeedbackCue::Sale:       return SaleSound;
	default:                         return ElevatorSound;
	}
}
