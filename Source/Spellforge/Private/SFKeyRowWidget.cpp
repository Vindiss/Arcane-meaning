#include "SFKeyRowWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

/** Event : branche le bouton « KeyButton ». */
void USFKeyRowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (UButton* Button = Cast<UButton>(GetWidgetFromName(TEXT("KeyButton"))))
	{
		Button->OnClicked.AddUniqueDynamic(this, &USFKeyRowWidget::HandleClicked);
	}
}

/** Remplit la ligne avec le nom de la commande et sa touche. */
void USFKeyRowWidget::Setup(FName InCommand, const FText& Label, const FText& KeyName)
{
	Command = InCommand;
	if (UTextBlock* Text = Cast<UTextBlock>(GetWidgetFromName(TEXT("LabelText"))))
	{
		Text->SetText(Label);
	}
	SetKeyName(KeyName);
}

/** Change le texte du bouton. */
void USFKeyRowWidget::SetKeyName(const FText& KeyName)
{
	if (UTextBlock* Text = Cast<UTextBlock>(GetWidgetFromName(TEXT("KeyText"))))
	{
		Text->SetText(KeyName);
	}
}

/** Event : le bouton de la touche est cliqué. */
void USFKeyRowWidget::HandleClicked()
{
	OnClicked.ExecuteIfBound(Command);
}
