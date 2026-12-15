#include "SFPlayerController.h"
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
	if (Input && DefaultMappingContext)
	{
		Input->AddMappingContext(DefaultMappingContext, 0);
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
