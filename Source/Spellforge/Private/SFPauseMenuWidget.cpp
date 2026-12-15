#include "SFPauseMenuWidget.h"
#include "SFOptionsWidget.h"
#include "SFMineralBase.h"
#include "Components/Button.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

/** Event : affiche la souris et branche les boutons. */
void USFPauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->SetInputMode(FInputModeUIOnly());
		PlayerController->bShowMouseCursor = true;
	}
	if (UButton* Button = Cast<UButton>(GetWidgetFromName(TEXT("Menu_B"))))
	{
		Button->OnClicked.AddUniqueDynamic(this, &USFPauseMenuWidget::OnMenuClicked);
	}
	if (UButton* Button = Cast<UButton>(GetWidgetFromName(TEXT("Options_B"))))
	{
		Button->OnClicked.AddUniqueDynamic(this, &USFPauseMenuWidget::OnOptionsClicked);
	}
	if (UButton* Button = Cast<UButton>(GetWidgetFromName(TEXT("Quit_B"))))
	{
		Button->OnClicked.AddUniqueDynamic(this, &USFPauseMenuWidget::OnQuitClicked);
	}
	if (UButton* Button = Cast<UButton>(GetWidgetFromName(TEXT("QuitterMenu_B"))))
	{
		Button->OnClicked.AddUniqueDynamic(this, &USFPauseMenuWidget::OnCloseClicked);
	}
	if (UButton* Button = Cast<UButton>(GetWidgetFromName(TEXT("Clear_Minerai"))))
	{
		Button->OnClicked.AddUniqueDynamic(this, &USFPauseMenuWidget::OnClearMineralsClicked);
	}
}

/** Event : retourne au menu principal. */
void USFPauseMenuWidget::OnMenuClicked()
{
	UGameplayStatics::OpenLevel(this, MenuLevel);
}

/** Event : ouvre l'écran Options. */
void USFPauseMenuWidget::OnOptionsClicked()
{
	USFOptionsWidget::Open(GetOwningPlayer(), OptionsWidgetClass);
}

/** Event : quitte le jeu. */
void USFPauseMenuWidget::OnQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
}

/** Event : ferme le menu et reprend le jeu. */
void USFPauseMenuWidget::OnCloseClicked()
{
	APlayerController* PlayerController = GetOwningPlayer();
	RemoveFromParent();
	if (PlayerController)
	{
		PlayerController->bShowMouseCursor = false;
		PlayerController->SetInputMode(FInputModeGameOnly());
	}
}

/** Event : supprime tous les minerais du niveau. */
void USFPauseMenuWidget::OnClearMineralsClicked()
{
	for (TActorIterator<ASFMineralBase> It(GetWorld()); It; ++It)
	{
		It->Destroy();
	}
}
