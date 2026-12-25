#include "SFSettingsSubsystem.h"
#include "Async/Async.h"
#include "HAL/IConsoleManager.h"
#include "Internationalization/TextLocalizationManager.h"
#include "SFSettingsSave.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Internationalization/TextLocalizationManager.h"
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
		KeyOverrides = Saved->KeyOverrides;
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

/** Change la langue sans bloquer l'image pendant la lecture de la traduction. */
void USFSettingsSubsystem::SetLanguageAsync(const FString& Code, TFunction<void()> OnReady)
{
	// Le réglage d'Unreal n'est activé que le temps de ce changement.
	IConsoleVariable* Async = IConsoleManager::Get().FindConsoleVariable(TEXT("Localization.AsyncLoadLocalizationDataOnLanguageChange"));
	const bool bPrevious = Async && Async->GetBool();
	if (Async)
	{
		Async->SetWithCurrentPriority(true);
	}
	Language = Code;
	ApplyLanguage();
	if (Async)
	{
		Async->SetWithCurrentPriority(bPrevious);
	}

	TWeakObjectPtr<USFSettingsSubsystem> WeakThis(this);
	FTextLocalizationManager::Get().NotifyWhenAsyncTasksCompleted([WeakThis, OnReady = MoveTemp(OnReady)]() mutable
	{
		// La fin de lecture arrive sur un autre fil.
		AsyncTask(ENamedThreads::GameThread, [WeakThis, OnReady = MoveTemp(OnReady)]()
		{
			if (WeakThis.IsValid())
			{
				WeakThis->OnSettingsChanged.Broadcast();
			}
			if (OnReady)
			{
				OnReady();
			}
		});
	});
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

#if WITH_EDITOR
	// En jeu dans l'éditeur, les traductions ne sont pas chargées : on active leur aperçu.
	if (GIsEditor)
	{
		FTextLocalizationManager::Get().EnableGameLocalizationPreview(Language);
	}
#endif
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
	Data->KeyOverrides = KeyOverrides;
	UGameplayStatics::SaveGameToSlot(Data, SlotName, 0);
}

/** Liste des commandes réaffectables, dans l'ordre d'affichage. */
const TArray<FSFKeyCommand>& USFSettingsSubsystem::GetKeyCommands()
{
	static const TArray<FSFKeyCommand> Commands = {
		{ SFKey::Forward, NSLOCTEXT("SFKeys", "Forward", "Avancer"), EKeys::Z, true },
		{ SFKey::Back, NSLOCTEXT("SFKeys", "Back", "Reculer"), EKeys::S, true },
		{ SFKey::Left, NSLOCTEXT("SFKeys", "Left", "Aller à gauche"), EKeys::Q, true },
		{ SFKey::Right, NSLOCTEXT("SFKeys", "Right", "Aller à droite"), EKeys::D, true },
		{ SFKey::Jump, NSLOCTEXT("SFKeys", "Jump", "Sauter"), EKeys::SpaceBar, true },
		{ SFKey::Sprint, NSLOCTEXT("SFKeys", "Sprint", "Courir"), EKeys::LeftShift, true },
		{ SFKey::Use, NSLOCTEXT("SFKeys", "Use", "Utiliser / figer"), EKeys::LeftMouseButton, false },
		{ SFKey::Grab, NSLOCTEXT("SFKeys", "Grab", "Saisir / tourner"), EKeys::RightMouseButton, false },
		{ SFKey::Interact, NSLOCTEXT("SFKeys", "Interact", "Interagir / équiper"), EKeys::E, false },
		{ SFKey::Drop, NSLOCTEXT("SFKeys", "Drop", "Poser / lancer"), EKeys::A, false },
		{ SFKey::Activate, NSLOCTEXT("SFKeys", "Activate", "Activer / éteindre"), EKeys::F, false },
		{ SFKey::Precision, NSLOCTEXT("SFKeys", "Precision", "Construction précise"), EKeys::B, false },
		{ SFKey::Rotate, NSLOCTEXT("SFKeys", "Rotate", "Tourner la construction"), EKeys::R, false },
		{ SFKey::Distance, NSLOCTEXT("SFKeys", "Distance", "Distance (+ molette)"), EKeys::LeftControl, false },
		{ SFKey::Pause, NSLOCTEXT("SFKeys", "Pause", "Menu pause"), EKeys::P, false },
	};
	return Commands;
}

/** Touche actuellement attribuée à une commande. */
FKey USFSettingsSubsystem::GetKey(FName Command) const
{
	if (const FKey* Override = KeyOverrides.Find(Command))
	{
		return *Override;
	}
	for (const FSFKeyCommand& Entry : GetKeyCommands())
	{
		if (Entry.Id == Command)
		{
			return Entry.DefaultKey;
		}
	}
	return EKeys::Invalid;
}

/** Vrai si cette touche peut être attribuée. */
bool USFSettingsSubsystem::CanBindKey(const FKey& Key)
{
	// Échap annule la saisie ; la molette et les axes ne sont pas des touches.
	return Key.IsValid() && Key != EKeys::Escape && Key != EKeys::MouseScrollUp && Key != EKeys::MouseScrollDown
		&& !Key.IsGamepadKey() && !Key.IsTouch() && !Key.IsAxis1D() && !Key.IsAxis2D() && !Key.IsAxis3D();
}

/** Attribue une touche ; la commande qui l'avait déjà reçoit l'ancienne. */
void USFSettingsSubsystem::SetKey(FName Command, const FKey& Key)
{
	if (!CanBindKey(Key))
	{
		return;
	}
	const FKey Previous = GetKey(Command);
	for (const FSFKeyCommand& Entry : GetKeyCommands())
	{
		if (Entry.Id != Command && GetKey(Entry.Id) == Key)
		{
			KeyOverrides.Add(Entry.Id, Previous);
		}
	}
	KeyOverrides.Add(Command, Key);
	OnKeysChanged.Broadcast();
}

/** Remet toutes les touches d'origine. */
void USFSettingsSubsystem::ResetKeys()
{
	KeyOverrides.Empty();
	OnKeysChanged.Broadcast();
}

/** Nom court d'une touche pour l'aide à l'écran. */
FString USFSettingsSubsystem::GetShortKeyName(const FKey& Key)
{
	if (Key == EKeys::LeftMouseButton)
	{
		return TEXT("LMB");
	}
	if (Key == EKeys::RightMouseButton)
	{
		return TEXT("RMB");
	}
	return Key.GetDisplayName(false).ToString();
}

/** Remplace les repères d'un texte d'aide par les touches actuelles. */
FString USFSettingsSubsystem::FormatKeyHints(const FString& Text) const
{
	const TPair<const TCHAR*, FName> Tokens[] = {
		{ TEXT("LMB]"), SFKey::Use }, { TEXT("RMB]"), SFKey::Grab }, { TEXT("E]"), SFKey::Interact },
		{ TEXT("A]"), SFKey::Drop }, { TEXT("F]"), SFKey::Activate }, { TEXT("B]"), SFKey::Precision },
		{ TEXT("R]"), SFKey::Rotate } };
	FString Result = Text;
	// Deux passes, sinon un échange de touches serait remplacé deux fois.
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Tokens); ++Index)
	{
		const FString Mark = FString::Printf(TEXT("\x01%d\x02"), Index);
		Result.ReplaceInline(*(FString(TEXT("[")) + Tokens[Index].Key), *(TEXT("[") + Mark), ESearchCase::CaseSensitive);
		Result.ReplaceInline(*(FString(TEXT("[Hold ")) + Tokens[Index].Key), *(TEXT("[Hold ") + Mark), ESearchCase::CaseSensitive);
	}
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Tokens); ++Index)
	{
		const FString Mark = FString::Printf(TEXT("\x01%d\x02"), Index);
		Result.ReplaceInline(*Mark, *(GetShortKeyName(GetKey(Tokens[Index].Value)) + TEXT("]")), ESearchCase::CaseSensitive);
	}
	return Result;
}

/** Nom en français d'une touche pour l'écran Options. */
FText USFSettingsSubsystem::GetKeyLabel(const FKey& Key)
{
	static const TMap<FKey, FText> Names = {
		{ EKeys::LeftMouseButton, NSLOCTEXT("SFKeys", "LMB", "Clic gauche") },
		{ EKeys::RightMouseButton, NSLOCTEXT("SFKeys", "RMB", "Clic droit") },
		{ EKeys::MiddleMouseButton, NSLOCTEXT("SFKeys", "MMB", "Clic molette") },
		{ EKeys::ThumbMouseButton, NSLOCTEXT("SFKeys", "Mouse4", "Souris 4") },
		{ EKeys::ThumbMouseButton2, NSLOCTEXT("SFKeys", "Mouse5", "Souris 5") },
		{ EKeys::SpaceBar, NSLOCTEXT("SFKeys", "Space", "Espace") },
		{ EKeys::LeftShift, NSLOCTEXT("SFKeys", "LShift", "Maj gauche") },
		{ EKeys::RightShift, NSLOCTEXT("SFKeys", "RShift", "Maj droite") },
		{ EKeys::LeftControl, NSLOCTEXT("SFKeys", "LCtrl", "Ctrl gauche") },
		{ EKeys::RightControl, NSLOCTEXT("SFKeys", "RCtrl", "Ctrl droit") },
		{ EKeys::LeftAlt, NSLOCTEXT("SFKeys", "LAlt", "Alt") },
		{ EKeys::RightAlt, NSLOCTEXT("SFKeys", "RAlt", "Alt Gr") },
		{ EKeys::Enter, NSLOCTEXT("SFKeys", "Enter", "Entrée") },
		{ EKeys::BackSpace, NSLOCTEXT("SFKeys", "BackSpace", "Retour arr.") },
		{ EKeys::CapsLock, NSLOCTEXT("SFKeys", "Caps", "Verr. maj") },
		{ EKeys::Up, NSLOCTEXT("SFKeys", "Up", "Flèche haut") },
		{ EKeys::Down, NSLOCTEXT("SFKeys", "Down", "Flèche bas") },
		{ EKeys::Left, NSLOCTEXT("SFKeys", "ArrowLeft", "Flèche gauche") },
		{ EKeys::Right, NSLOCTEXT("SFKeys", "ArrowRight", "Flèche droite") } };
	const FText* Name = Names.Find(Key);
	return Name ? *Name : Key.GetDisplayName(false);
}
