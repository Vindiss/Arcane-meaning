// SpellForge - menu principal (sf-08).

#include "UI/SFMainMenuWidget.h"

#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Core/SFSaveSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

USFMainMenuWidget::USFMainMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	GameLevel = TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/70_environment/LVL/LVL_Mine-L0.LVL_Mine-L0")));
}

void USFMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (PlayButton)
	{
		PlayButton->OnClicked.AddUniqueDynamic(this, &USFMainMenuWidget::HandlePlayClicked);
	}
	if (OptionsButton)
	{
		OptionsButton->OnClicked.AddUniqueDynamic(this, &USFMainMenuWidget::HandleOptionsClicked);
	}
	if (QuitButton)
	{
		QuitButton->OnClicked.AddUniqueDynamic(this, &USFMainMenuWidget::HandleQuitClicked);
	}

	const UGameInstance* GameInstance = GetGameInstance();
	if (USFSaveSubsystem* Save = GameInstance ? GameInstance->GetSubsystem<USFSaveSubsystem>() : nullptr)
	{
		Save->SetAutoSaveEnabled(false);
	}
}

void USFMainMenuWidget::RefreshTexts()
{
	SetLabel(PlayLabel, TEXT("Menu.Play"));
	SetLabel(OptionsLabel, TEXT("Menu.Options"));
	SetLabel(QuitLabel, TEXT("Menu.Quit"));
}

void USFMainMenuWidget::HandlePlayClicked()
{
	const UGameInstance* GameInstance = GetGameInstance();
	if (USFSaveSubsystem* Save = GameInstance ? GameInstance->GetSubsystem<USFSaveSubsystem>() : nullptr)
	{
		Save->SetAutoSaveEnabled(true);
	}
	SetMenuInput(false);
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, GameLevel);
}

void USFMainMenuWidget::HandleOptionsClicked()
{
	OpenOptions();
}

void USFMainMenuWidget::HandleQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}
