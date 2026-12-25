#include "SFPlayerController.h"
#include "SFSettingsSubsystem.h"
#include "EnhancedActionKeyMapping.h"
#include "InputModifiers.h"
#include "InputTriggers.h"
#include "Blueprint/UserWidget.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/LocalPlayer.h"

/** Event : active les commandes du joueur local. */
void ASFPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalPlayerController())
	{
		return;
	}
	UEnhancedInputLocalPlayerSubsystem* Input =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	ApplyKeyBindings();
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this))
	{
		Settings->OnKeysChanged.AddUObject(this, &ASFPlayerController::ApplyKeyBindings);
	}
	if (ShouldUseTouchControls())
	{
		if (UUserWidget* Widget = CreateWidget<UUserWidget>(this, TouchControlsWidgetClass))
		{
			Widget->AddToPlayerScreen(0);
		}
	}
	else if (Input && MouseLookMappingContext)
	{
		Input->AddMappingContext(MouseLookMappingContext, 0);
	}
}

/** Vrai si l'interface tactile doit être utilisée. */
bool ASFPlayerController::ShouldUseTouchControls() const
{
	const FString Platform = UGameplayStatics::GetPlatformName();
	return Platform == TEXT("IOS") || Platform == TEXT("Android") || bForceTouchControls;
}

/** Installe le contexte d'entrée avec les touches choisies par le joueur. */
void ASFPlayerController::ApplyKeyBindings()
{
	UEnhancedInputLocalPlayerSubsystem* Input =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!Input || !DefaultMappingContext)
	{
		return;
	}
	if (ActiveMappingContext)
	{
		Input->RemoveMappingContext(ActiveMappingContext);
	}
	// On travaille sur une copie : l'asset du projet n'est jamais modifié.
	ActiveMappingContext = DuplicateObject<UInputMappingContext>(DefaultMappingContext, this);

	if (const USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this))
	{
		TArray<TPair<FEnhancedActionKeyMapping, FKey>> Changes;
		for (const FEnhancedActionKeyMapping& Mapping : ActiveMappingContext->GetMappings())
		{
			for (const FSFKeyCommand& Command : USFSettingsSubsystem::GetKeyCommands())
			{
				const FKey Key = Settings->GetKey(Command.Id);
				if (Mapping.Key == Command.DefaultKey && Key != Command.DefaultKey)
				{
					Changes.Emplace(Mapping, Key);
				}
			}
		}
		// Tout retirer avant de tout remettre, pour que les échanges de touches fonctionnent.
		for (const TPair<FEnhancedActionKeyMapping, FKey>& Change : Changes)
		{
			ActiveMappingContext->UnmapKey(Change.Key.Action, Change.Key.Key);
		}
		for (const TPair<FEnhancedActionKeyMapping, FKey>& Change : Changes)
		{
			FEnhancedActionKeyMapping& Added = ActiveMappingContext->MapKey(Change.Key.Action, Change.Value);
			Added.Modifiers = Change.Key.Modifiers;
			Added.Triggers = Change.Key.Triggers;
		}
	}
	Input->AddMappingContext(ActiveMappingContext, 0);
}
