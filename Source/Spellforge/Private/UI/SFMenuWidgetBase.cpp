// SpellForge - base commune des menus (sf-08).

#include "UI/SFMenuWidgetBase.h"

#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"
#include "UI/SFOptionsWidget.h"
#include "UI/SFUIText.h"

USFMenuWidgetBase::USFMenuWidgetBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	OptionsWidgetClass = USFOptionsWidget::StaticClass();
}

void USFMenuWidgetBase::OpenOptions()
{
	if (OptionsWidget || !OptionsWidgetClass)
	{
		return;
	}
	OptionsWidget = CreateWidget<USFOptionsWidget>(GetOwningPlayer(), OptionsWidgetClass);
	if (OptionsWidget)
	{
		OptionsWidget->OnClosed.AddUniqueDynamic(this, &USFMenuWidgetBase::HandleOptionsClosed);
		OptionsWidget->AddToViewport(100);
		SetVisibility(ESlateVisibility::Hidden);
	}
}

void USFMenuWidgetBase::NativeConstruct()
{
	Super::NativeConstruct();
	SetMenuInput(true);
	RefreshTexts();
}

void USFMenuWidgetBase::NativeDestruct()
{
	if (OptionsWidget)
	{
		OptionsWidget->RemoveFromParent();
		OptionsWidget = nullptr;
	}
	Super::NativeDestruct();
}

void USFMenuWidgetBase::SetMenuInput(bool bMenu)
{
	APlayerController* Player = GetOwningPlayer();
	if (!Player)
	{
		return;
	}
	Player->SetShowMouseCursor(bMenu);
	if (bMenu)
	{
		Player->SetInputMode(FInputModeUIOnly());
	}
	else
	{
		Player->SetInputMode(FInputModeGameOnly());
	}
}

void USFMenuWidgetBase::SetLabel(UTextBlock* Label, const TCHAR* Key)
{
	if (Label)
	{
		Label->SetText(SFUIText::Get(Key));
	}
}

void USFMenuWidgetBase::HandleOptionsClosed()
{
	OptionsWidget = nullptr;
	SetVisibility(ESlateVisibility::Visible);
	RefreshTexts();
}
