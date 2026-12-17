#include "SFSettingsSubsystem.h"
#include "SFSettingsSave.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetInternationalizationLibrary.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

DEFINE_LOG_CATEGORY_STATIC(LogSFSettings, Log, All);

const FString USFSettingsSubsystem::SlotName = TEXT("SFSettings");

/** Chemins des catégories de sons et du mixage (créés dans l'éditeur). */
static const TCHAR* const SFMusicClassPath = TEXT("/Game/Audio/SC_Music.SC_Music");
static const TCHAR* const SFSfxClassPath = TEXT("/Game/Audio/SC_SFX.SC_SFX");
static const TCHAR* const SFMixPath = TEXT("/Game/Audio/SM_Settings.SM_Settings");

/** Retrouve le sous-système depuis n'importe quel objet du monde. */
USFSettingsSubsystem* USFSettingsSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* Game = World ? World->GetGameInstance() : nullptr;
	return Game ? Game->GetSubsystem<USFSettingsSubsystem>() : nullptr;
}

/** Event : charge les réglages enregistrés puis les applique. */
void USFSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// Qualité de départ : celle que le moteur utilise déjà.
	if (const UGameUserSettings* Engine = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		const int32 Level = Engine->GetOverallScalabilityLevel();
		GraphicsQuality = Level >= 0 ? FMath::Clamp(Level, 0, 3) : 2;
	}

	if (const USFSettingsSave* Saved = Cast<USFSettingsSave>(UGameplayStatics::LoadGameFromSlot(SlotName, 0)))
	{
		MouseSensitivity = FMath::Clamp(Saved->MouseSensitivity, MinSensitivity, MaxSensitivity);
		FieldOfView = FMath::Clamp(Saved->FieldOfView, MinFieldOfView, MaxFieldOfView);
		MusicVolume = FMath::Clamp(Saved->MusicVolume, 0.f, 1.f);
		SfxVolume = FMath::Clamp(Saved->SfxVolume, 0.f, 1.f);
		Language = Saved->Language;
		GraphicsQuality = FMath::Clamp(Saved->GraphicsQuality, 0, 3);
		bReduceEffects = Saved->bReduceEffects;
	}

	WorldInitHandle = FWorldDelegates::OnPostWorldInitialization.AddUObject(this, &USFSettingsSubsystem::OnWorldInitialized);
	ApplyLanguage();
	ApplyGraphics();
	ApplyAudio();
}

/** Event : retire l'écoute des mondes. */
void USFSettingsSubsystem::Deinitialize()
{
	FWorldDelegates::OnPostWorldInitialization.Remove(WorldInitHandle);
	Super::Deinitialize();
}

/** Event : un monde de jeu vient d'être initialisé, le mixage doit y être remis. */
void USFSettingsSubsystem::OnWorldInitialized(UWorld* World, const UWorld::InitializationValues Values)
{
	if (World && World->IsGameWorld() && World->GetGameInstance() == GetGameInstance())
	{
		MixedWorld.Reset();
		ApplyAudio(World);
	}
}

/** Change la sensibilité de la souris. */
void USFSettingsSubsystem::SetMouseSensitivity(float Value)
{
	MouseSensitivity = FMath::Clamp(Value, MinSensitivity, MaxSensitivity);
	OnSettingsChanged.Broadcast();
}

/** Change le champ de vision. */
void USFSettingsSubsystem::SetFieldOfView(float Value)
{
	FieldOfView = FMath::Clamp(Value, MinFieldOfView, MaxFieldOfView);
	OnSettingsChanged.Broadcast();
}

/** Change le volume de la musique. */
void USFSettingsSubsystem::SetMusicVolume(float Value)
{
	MusicVolume = FMath::Clamp(Value, 0.f, 1.f);
	ApplyAudio();
	OnSettingsChanged.Broadcast();
}

/** Change le volume des effets sonores. */
void USFSettingsSubsystem::SetSfxVolume(float Value)
{
	SfxVolume = FMath::Clamp(Value, 0.f, 1.f);
	ApplyAudio();
	OnSettingsChanged.Broadcast();
}

/** Change la langue (« fr » ou « en »). */
void USFSettingsSubsystem::SetLanguage(const FString& Code)
{
	Language = Code;
	ApplyLanguage();
	OnSettingsChanged.Broadcast();
}

/** Change la qualité graphique. */
void USFSettingsSubsystem::SetGraphicsQuality(int32 Value)
{
	GraphicsQuality = FMath::Clamp(Value, 0, 3);
	ApplyGraphics();
	OnSettingsChanged.Broadcast();
}

/** Active ou coupe la réduction des effets. */
void USFSettingsSubsystem::SetReduceEffects(bool bValue)
{
	bReduceEffects = bValue;
	ApplyGraphics();
	OnSettingsChanged.Broadcast();
}

/** Remet tous les réglages à leur valeur par défaut. */
void USFSettingsSubsystem::ResetToDefaults()
{
	MouseSensitivity = 1.f;
	FieldOfView = DefaultFieldOfView;
	MusicVolume = 1.f;
	SfxVolume = 1.f;
	Language = TEXT("fr");
	GraphicsQuality = 2;
	bReduceEffects = false;
	ApplyLanguage();
	ApplyGraphics();
	ApplyAudio();
	OnSettingsChanged.Broadcast();
}

/** Applique la qualité graphique, puis la réduction des effets par-dessus. */
void USFSettingsSubsystem::ApplyGraphics()
{
	UGameUserSettings* Engine = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	if (!Engine)
	{
		return;
	}
	Engine->SetOverallScalabilityLevel(GraphicsQuality);
	if (bReduceEffects)
	{
		// Qualité des effets (particules, etc.) au minimum, quelle que soit la qualité générale.
		Engine->SetVisualEffectQuality(0);
	}
	Engine->ApplyNonResolutionSettings();
	Engine->SaveSettings();
}

/** Applique la langue. */
void USFSettingsSubsystem::ApplyLanguage()
{
	UKismetInternationalizationLibrary::SetCurrentCulture(Language, true);
}

/** Applique le volume des sons au monde indiqué (monde courant si vide). */
void USFSettingsSubsystem::ApplyAudio(UWorld* World)
{
	if (!World)
	{
		World = GetWorld();
	}
	if (!World)
	{
		return;
	}
	USoundMix* Mix = LoadObject<USoundMix>(nullptr, SFMixPath, nullptr, LOAD_NoWarn);
	USoundClass* Music = LoadObject<USoundClass>(nullptr, SFMusicClassPath, nullptr, LOAD_NoWarn);
	USoundClass* Sfx = LoadObject<USoundClass>(nullptr, SFSfxClassPath, nullptr, LOAD_NoWarn);
	if (!Mix || !Music || !Sfx)
	{
		if (!bWarnedAudio)
		{
			UE_LOG(LogSFSettings, Warning, TEXT("Catégories de sons introuvables (/Game/Audio) : volumes sans effet."));
			bWarnedAudio = true;
		}
		return;
	}
	// Le mixage n'est activé qu'une fois par monde, ensuite on ne fait que changer les volumes.
	if (MixedWorld.Get() != World)
	{
		UGameplayStatics::PushSoundMixModifier(World, Mix);
		MixedWorld = World;
	}
	UGameplayStatics::SetSoundMixClassOverride(World, Mix, Music, MusicVolume, 1.f, 0.f, true);
	UGameplayStatics::SetSoundMixClassOverride(World, Mix, Sfx, SfxVolume, 1.f, 0.f, true);
}

/** Enregistre les réglages sur le disque. */
void USFSettingsSubsystem::SaveSettings() const
{
	USFSettingsSave* Data = Cast<USFSettingsSave>(UGameplayStatics::CreateSaveGameObject(USFSettingsSave::StaticClass()));
	if (!Data)
	{
		return;
	}
	Data->MouseSensitivity = MouseSensitivity;
	Data->FieldOfView = FieldOfView;
	Data->MusicVolume = MusicVolume;
	Data->SfxVolume = SfxVolume;
	Data->Language = Language;
	Data->GraphicsQuality = GraphicsQuality;
	Data->bReduceEffects = bReduceEffects;
	UGameplayStatics::SaveGameToSlot(Data, SlotName, 0);
}
