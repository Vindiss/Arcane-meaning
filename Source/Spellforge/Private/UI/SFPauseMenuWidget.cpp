// SpellForge - menu pause (sf-08).

#include "UI/SFPauseMenuWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Core/SFSaveSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

USFPauseMenuWidget::USFPauseMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	MainMenuLevel = TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/70_environment/LVL/LVL_Menu.LVL_Menu")));
}

void USFPauseMenuWidget::Resume()
{
	UGameplayStatics::SetGamePaused(this, false);
	SetMenuInput(false);
	RemoveFromParent();
}

void USFPauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	UGameplayStatics::SetGamePaused(this, true);
	bLeaveWithoutSaving = false;

	if (ResumeButton)
	{
		ResumeButton->OnClicked.AddUniqueDynamic(this, &USFPauseMenuWidget::HandleResumeClicked);
	}
	if (OptionsButton)
	{
		OptionsButton->OnClicked.AddUniqueDynamic(this, &USFPauseMenuWidget::HandleOptionsClicked);
	}
	if (SaveButton)
	{
		SaveButton->OnClicked.AddUniqueDynamic(this, &USFPauseMenuWidget::HandleSaveClicked);
	}
	if (MainMenuButton)
	{
		MainMenuButton->OnClicked.AddUniqueDynamic(this, &USFPauseMenuWidget::HandleMainMenuClicked);
	}
	if (StatusText)
	{
		StatusText->SetText(FText::GetEmpty());
	}
}

void USFPauseMenuWidget::RefreshTexts()
{
	SetLabel(ResumeLabel, TEXT("Pause.Resume"));
	SetLabel(OptionsLabel, TEXT("Menu.Options"));
	SetLabel(SaveLabel, TEXT("Pause.Save"));
	SetLabel(MainMenuLabel, TEXT("Pause.MainMenu"));
}

void USFPauseMenuWidget::HandleResumeClicked()
{
	Resume();
}

void USFPauseMenuWidget::HandleOptionsClicked()
{
	OpenOptions();
}

void USFPauseMenuWidget::HandleSaveClicked()
{
	SaveAndReport();
}

void USFPauseMenuWidget::HandleMainMenuClicked()
{
	if (!SaveAndReport() && !bLeaveWithoutSaving)
	{
		bLeaveWithoutSaving = true;
		return;
	}
	UGameplayStatics::SetGamePaused(this, false);
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, MainMenuLevel);
}

bool USFPauseMenuWidget::SaveAndReport()
{
	const UGameInstance* GameInstance = GetGameInstance();
	USFSaveSubsystem* Save = GameInstance ? GameInstance->GetSubsystem<USFSaveSubsystem>() : nullptr;
	const bool bSaved = Save && Save->SaveGame();
	SetLabel(StatusText, bSaved ? TEXT("Pause.Saved") : TEXT("Pause.SaveFailed"));
	return bSaved;
}
