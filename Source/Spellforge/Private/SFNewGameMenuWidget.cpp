#include "SFNewGameMenuWidget.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

/** Event : branche les boutons. */
void USFNewGameMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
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

/** Event : quitte le jeu. */
void USFNewGameMenuWidget::OnQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, UGameplayStatics::GetPlayerController(this, 0), EQuitPreference::Quit, false);
}
