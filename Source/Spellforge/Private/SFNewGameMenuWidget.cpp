#include "SFNewGameMenuWidget.h"
#include "SFOptionsWidget.h"
#include "SFSettingsSubsystem.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

/** Event : branche les boutons. */
void USFNewGameMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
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
}

/** Event : lance une nouvelle partie. */
void USFNewGameMenuWidget::OnNewGameClicked()
{
	UGameplayStatics::OpenLevel(this, NewGameLevel);
}

/** Event : ouvre l'écran Options. */
void USFNewGameMenuWidget::OnOptionsClicked()
{
	USFOptionsWidget::Open(GetOwningPlayer(), OptionsWidgetClass);
}

/** Event : quitte le jeu. */
void USFNewGameMenuWidget::OnQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, UGameplayStatics::GetPlayerController(this, 0), EQuitPreference::Quit, false);
}
