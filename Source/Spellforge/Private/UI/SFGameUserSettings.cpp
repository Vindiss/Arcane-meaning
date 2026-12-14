// SpellForge - réglages du joueur (sf-08).

#include "UI/SFGameUserSettings.h"

#include "Engine/Engine.h"
#include "Internationalization/Internationalization.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"
#include "UI/SFFeedbackSettings.h"

USFGameUserSettings* USFGameUserSettings::GetSFSettings()
{
	USFGameUserSettings* Settings = GEngine ? Cast<USFGameUserSettings>(GEngine->GetGameUserSettings()) : nullptr;
	static bool bWarned = false;
	if (!Settings && !bWarned)
	{
		bWarned = true;
		UE_LOG(LogTemp, Warning, TEXT("SpellForge : choisir SFGameUserSettings dans Project Settings > Engine > General Settings."));
	}
	return Settings;
}

void USFGameUserSettings::SetToDefaults()
{
	Super::SetToDefaults();

	MouseSensitivity = 1.f;
	FieldOfView = DefaultFieldOfView;
	MusicVolume = 1.f;
	SfxVolume = 1.f;
	Language = TEXT("fr");
	bReducedEffects = false;
}

void USFGameUserSettings::ValidateSettings()
{
	Super::ValidateSettings();

	SetMouseSensitivity(MouseSensitivity);
	SetFieldOfView(FieldOfView);
	SetMusicVolume(MusicVolume);
	SetSfxVolume(SfxVolume);
	if (Language != TEXT("fr") && Language != TEXT("en"))
	{
		Language = TEXT("fr");
	}
}

void USFGameUserSettings::SetMouseSensitivity(float Value)
{
	MouseSensitivity = FMath::Clamp(Value, MinMouseSensitivity, MaxMouseSensitivity);
}

void USFGameUserSettings::SetFieldOfView(float Value)
{
	FieldOfView = FMath::Clamp(Value, MinFieldOfView, MaxFieldOfView);
}

void USFGameUserSettings::SetMusicVolume(float Value)
{
	MusicVolume = FMath::Clamp(Value, 0.f, 1.f);
}

void USFGameUserSettings::SetSfxVolume(float Value)
{
	SfxVolume = FMath::Clamp(Value, 0.f, 1.f);
}

void USFGameUserSettings::SetLanguage(const FString& Culture)
{
	if (Culture == TEXT("fr") || Culture == TEXT("en"))
	{
		Language = Culture;
	}
}

void USFGameUserSettings::ApplyAudio(const UObject* WorldContext)
{
	if (!WorldContext)
	{
		return;
	}
	if (!VolumeMix)
	{
		VolumeMix = NewObject<USoundMix>(this, NAME_None, RF_Transient);
	}

	const USFFeedbackSettings* Feedback = GetDefault<USFFeedbackSettings>();
	auto Override = [this, WorldContext](const TSoftObjectPtr<USoundClass>& Class, float Volume)
	{
		if (USoundClass* SoundClass = Class.LoadSynchronous())
		{
			// Volume 0 est refusé par certains chemins audio : on reste juste au-dessus.
			UGameplayStatics::SetSoundMixClassOverride(WorldContext, VolumeMix, SoundClass,
				FMath::Max(Volume, 0.001f), 1.f, 0.f, true);
		}
	};
	Override(Feedback->SfxSoundClass, SfxVolume);
	Override(Feedback->MusicSoundClass, MusicVolume);
	UGameplayStatics::PushSoundMixModifier(WorldContext, VolumeMix);
}

void USFGameUserSettings::ApplyLanguage() const
{
	// Dans l'éditeur, changer la culture courante traduirait aussi l'éditeur.
	if (!GIsEditor)
	{
		FInternationalization::Get().SetCurrentCulture(Language);
	}
}

void USFGameUserSettings::NotifyChanged(const UObject* WorldContext)
{
	ApplyLanguage();
	ApplyAudio(WorldContext);
	OnSettingsChanged.Broadcast(this);
}
