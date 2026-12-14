// SpellForge - sons et effets de feedback (sf-08).

#include "UI/SFFeedbackSubsystem.h"

#include "Components/AudioComponent.h"
#include "Core/SFEventsSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UI/SFBurnOverlayWidget.h"
#include "UI/SFFeedbackSettings.h"
#include "UI/SFGameUserSettings.h"

void USFFeedbackSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (USFEventsSubsystem* Events = Collection.InitializeDependency<USFEventsSubsystem>())
	{
		Events->OnOreMined.AddUniqueDynamic(this, &USFFeedbackSubsystem::HandleOreMined);
		Events->OnOreSold.AddUniqueDynamic(this, &USFFeedbackSubsystem::HandleOreSold);
		Events->OnElevatorStateChanged.AddUniqueDynamic(this, &USFFeedbackSubsystem::HandleElevatorStateChanged);
	}
	WorldInitializedHandle = FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &USFFeedbackSubsystem::HandleWorldInitialized);
}

void USFFeedbackSubsystem::Deinitialize()
{
	FWorldDelegates::OnWorldInitializedActors.Remove(WorldInitializedHandle);

	if (USFEventsSubsystem* Events = GetGameInstance()->GetSubsystem<USFEventsSubsystem>())
	{
		Events->OnOreMined.RemoveDynamic(this, &USFFeedbackSubsystem::HandleOreMined);
		Events->OnOreSold.RemoveDynamic(this, &USFFeedbackSubsystem::HandleOreSold);
		Events->OnElevatorStateChanged.RemoveDynamic(this, &USFFeedbackSubsystem::HandleElevatorStateChanged);
	}
	if (USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings())
	{
		Settings->OnSettingsChanged.RemoveDynamic(this, &USFFeedbackSubsystem::HandleSettingsChanged);
	}

	Super::Deinitialize();
}

void USFFeedbackSubsystem::PlayCue(ESFFeedbackCue Cue)
{
	if (USoundBase* Sound = GetDefault<USFFeedbackSettings>()->GetSound(Cue).LoadSynchronous())
	{
		UGameplayStatics::PlaySound2D(GetGameInstance(), Sound);
	}
}

void USFFeedbackSubsystem::PlayCueAtLocation(ESFFeedbackCue Cue, FVector Location)
{
	if (USoundBase* Sound = GetDefault<USFFeedbackSettings>()->GetSound(Cue).LoadSynchronous())
	{
		UGameplayStatics::PlaySoundAtLocation(GetGameInstance(), Sound, Location);
	}
}

void USFFeedbackSubsystem::SetBurnLevel(ESFBurnLevel Level)
{
	BurnLevel = Level;
	RefreshBurnOverlay();
}

ESFBurnLevel USFFeedbackSubsystem::GetVisibleBurnLevel(ESFBurnLevel Requested, bool bReducedEffects)
{
	return bReducedEffects ? ESFBurnLevel::None : Requested;
}

void USFFeedbackSubsystem::HandleOreMined(const FSFOreInstance& Ore, AActor* Deposit)
{
	if (Deposit)
	{
		PlayCueAtLocation(ESFFeedbackCue::Extraction, Deposit->GetActorLocation());
	}
	else
	{
		PlayCue(ESFFeedbackCue::Extraction);
	}
}

void USFFeedbackSubsystem::HandleOreSold(const FSFOreInstance& Ore, int64 Value)
{
	// Les unités d'une même vente sont diffusées dans la même image.
	if (SaleBatch.Add(Value, FPlatformTime::Seconds(), 0.1))
	{
		PlayCue(ESFFeedbackCue::Sale);
	}
}

void USFFeedbackSubsystem::HandleElevatorStateChanged(ESFElevatorState NewState)
{
	if (ElevatorAudio)
	{
		ElevatorAudio->Stop();
		ElevatorAudio = nullptr;
	}

	if (NewState == ESFElevatorState::GoingUp || NewState == ESFElevatorState::GoingDown)
	{
		if (USoundBase* Sound = GetDefault<USFFeedbackSettings>()->GetSound(ESFFeedbackCue::Elevator).LoadSynchronous())
		{
			ElevatorAudio = UGameplayStatics::SpawnSound2D(GetGameInstance(), Sound);
		}
	}
}

void USFFeedbackSubsystem::HandleSettingsChanged(USFGameUserSettings* Settings)
{
	RefreshBurnOverlay();
}

void USFFeedbackSubsystem::HandleWorldInitialized(const FActorsInitializedParams& Params)
{
	if (!Params.World || Params.World->GetGameInstance() != GetGameInstance() || !Params.World->IsGameWorld())
	{
		return;
	}

	// L'effet et le son du monde précédent ne survivent pas au changement de niveau.
	BurnLevel = ESFBurnLevel::None;
	BurnOverlay = nullptr;
	ElevatorAudio = nullptr;
	SaleBatch.Reset();

	if (USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings())
	{
		Settings->OnSettingsChanged.AddUniqueDynamic(this, &USFFeedbackSubsystem::HandleSettingsChanged);
		Settings->ApplyLanguage();
		Settings->ApplyAudio(Params.World);
	}
}

void USFFeedbackSubsystem::RefreshBurnOverlay()
{
	const USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings();
	const ESFBurnLevel Visible = GetVisibleBurnLevel(BurnLevel, Settings && Settings->AreEffectsReduced());

	if (Visible != ESFBurnLevel::None && !BurnOverlay)
	{
		APlayerController* Player = GetGameInstance()->GetFirstLocalPlayerController();
		if (!Player)
		{
			return;
		}
		UClass* OverlayClass = GetDefault<USFFeedbackSettings>()->BurnOverlayClass.LoadSynchronous();
		if (!OverlayClass)
		{
			OverlayClass = USFBurnOverlayWidget::StaticClass();
		}
		BurnOverlay = CreateWidget<USFBurnOverlayWidget>(Player, OverlayClass);
		if (BurnOverlay)
		{
			BurnOverlay->AddToViewport(5);
		}
	}
	if (BurnOverlay)
	{
		BurnOverlay->SetBurnLevel(Visible);
	}
}
