#include "SFNewGameMenuWidget.h"
#include "SFLoadingSubsystem.h"
#include "SFLoadingWidget.h"
#include "SFOptionsWidget.h"
#include "SFSettingsSubsystem.h"
#include "SFUIFeedback.h"
#include "SFUIFeedbackStyle.h"
#include "Components/Button.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

/** Event : branche les boutons. */
void USFNewGameMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	// Menu en interface seule : sans cela, le premier clic capture la souris et masque le curseur.
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->SetInputMode(FInputModeUIOnly());
		PlayerController->bShowMouseCursor = true;
	}
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this))
	{
		Settings->ApplyAudio();
	}
	// Le GDD (18.2) ne prévoit que « Lancer une partie » et « Options » : « Continuer » est masqué tant que les sauvegardes n'existent pas.
	if (UWidget* Hidden = GetWidgetFromName(TEXT("ContinuerButton")))
	{
		Hidden->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (UButton* Button = Cast<UButton>(GetWidgetFromName(TEXT("OptionsButton"))))
	{
		Button->OnClicked.AddUniqueDynamic(this, &USFNewGameMenuWidget::OnOptionsClicked);
	}
	if (UButton* Button = Cast<UButton>(GetWidgetFromName(TEXT("NouvellePartieButton"))))
	{
		Button->OnClicked.AddUniqueDynamic(this, &USFNewGameMenuWidget::OnNewGameClicked);
	}
	if (UButton* Button = Cast<UButton>(GetWidgetFromName(TEXT("QuitterButton"))))
	{
		Button->OnClicked.AddUniqueDynamic(this, &USFNewGameMenuWidget::OnQuitClicked);
	}
	// Retours audio et visuels, puis apparition du titre et des boutons en cascade.
	if (!Feedback)
	{
		Feedback = USFUIFeedback::Create(this, FeedbackStyle);
	}
	Feedback->Play(ESFUISound::Open);
	Feedback->PlayIntro({ GetWidgetFromName(TEXT("TitleText")), GetWidgetFromName(TEXT("SubtitleText")),
		GetWidgetFromName(TEXT("NouvellePartieButton")), GetWidgetFromName(TEXT("OptionsButton")),
		GetWidgetFromName(TEXT("QuitterButton")) }, FVector2D(-90.f, 0.f));
}

/** Event : fait tourner le cercle d'invocation. */
void USFNewGameMenuWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (Feedback)
	{
		Feedback->Tick(InDeltaTime);
	}
	if (UWidget* Circle = GetWidgetFromName(TEXT("CercleImage")))
	{
		Circle->SetRenderTransformAngle(FMath::Fmod(Circle->GetRenderTransformAngle() + CircleDegreesPerSecond * InDeltaTime, 360.f));
	}
}

/** Event : lance une nouvelle partie. */
void USFNewGameMenuWidget::OnNewGameClicked()
{
	// Le mode de saisie survit au changement de niveau : on rend la souris au jeu avant de partir.
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->bShowMouseCursor = false;
		PlayerController->SetInputMode(FInputModeGameOnly());
	}
	USFLoadingSubsystem::OpenLevelWithScreen(this, NewGameLevel, LoadingScreenClass, LoadingTitle);
}

/** Event : ouvre l'écran Options. */
void USFNewGameMenuWidget::OnOptionsClicked()
{
	USFOptionsWidget::Open(GetOwningPlayer(), OptionsWidgetClass, this);
}

/** Event : quitte le jeu. */
void USFNewGameMenuWidget::OnQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, UGameplayStatics::GetPlayerController(this, 0), EQuitPreference::Quit, false);
}
