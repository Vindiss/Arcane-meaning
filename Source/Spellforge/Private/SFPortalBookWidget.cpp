#include "SFPortalBookWidget.h"
#include "SFSettingsSubsystem.h"
#include "SFPortal.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

void USFPortalBookButton::Setup(USFPortalBookWidget* InBook, int32 InCode)
{
	Book = InBook;
	Code = InCode;
	// Le clavier reste à la fenêtre.
	InitIsFocusable(false);
	OnClicked.AddUniqueDynamic(this, &USFPortalBookButton::HandleClicked);
}

void USFPortalBookButton::HandleClicked()
{
	if (Book)
	{
		Book->Choose(Code);
	}
}

/** Ouvre le carnet et passe en mode souris. */
void USFPortalBookWidget::Open(APlayerController* Player, ASFPortal* InPortal)
{
	USFPortalBookWidget* Book = Player && InPortal ? CreateWidget<USFPortalBookWidget>(Player) : nullptr;
	if (!Book)
	{
		return;
	}
	Book->Portal = InPortal;
	Book->SetIsFocusable(true);
	Book->Build();
	Book->AddToViewport(10);
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(Book->TakeWidget());
	Player->SetInputMode(Mode);
	Player->bShowMouseCursor = true;
}

/** Un titre, une ligne par portail connu (ses 4 marques et un bouton), puis Fermer. */
void USFPortalBookWidget::Build()
{
	const auto MakeText = [this](const FText& Content, int32 Size)
	{
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
		Text->SetText(Content);
		FSlateFontInfo Font = Text->GetFont();
		Font.Size = Size;
		Text->SetFont(Font);
		Text->SetJustification(ETextJustify::Center);
		return Text;
	};
	const auto MakeButton = [this, &MakeText](const FText& Label, int32 Code)
	{
		USFPortalBookButton* Button = WidgetTree->ConstructWidget<USFPortalBookButton>();
		Button->Setup(this, Code);
		Button->SetBackgroundColor(FLinearColor(0.05f, 0.09f, 0.14f));
		UTextBlock* Text = MakeText(Label, 16);
		Button->AddChild(Text);
		return Button;
	};

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Root;
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrushColor(FLinearColor(0.01f, 0.012f, 0.02f, 0.93f));
	Panel->SetPadding(FMargin(28.f, 22.f));
	UCanvasPanelSlot* PanelSlot = Root->AddChildToCanvas(Panel);
	PanelSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	PanelSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	PanelSlot->SetAutoSize(true);

	UVerticalBox* List = WidgetTree->ConstructWidget<UVerticalBox>();
	Panel->SetContent(List);
	List->AddChildToVerticalBox(MakeText(NSLOCTEXT("SpellForge", "BookTitle", "KNOWN PORTALS"), 20))
		->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));

	const TArray<ASFPortal*> Known = Portal->GetKnownPortals();
	if (Known.IsEmpty())
	{
		List->AddChildToVerticalBox(MakeText(NSLOCTEXT("SpellForge", "BookEmpty",
			"No portal called yet.\nDial one with the stones and it will be listed here."), 14));
	}
	else
	{
		// Au-delà de quelques lignes, la liste défile.
		USizeBox* Limit = WidgetTree->ConstructWidget<USizeBox>();
		Limit->SetMaxDesiredHeight(430.f);
		List->AddChildToVerticalBox(Limit);
		UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
		Limit->AddChild(Scroll);
		for (const ASFPortal* Other : Known)
		{
			const int32 Code = Other->PortalID;
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
			Scroll->AddChild(Row);
			int32 Divisor = 1000;
			for (int32 Index = 0; Index < 4; ++Index, Divisor /= 10)
			{
				UImage* Rune = WidgetTree->ConstructWidget<UImage>();
				if (UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Portal->RuneUIMaterial, this))
				{
					Material->SetScalarParameterValue(TEXT("Digit"), (Code / Divisor) % 10);
					Material->SetVectorParameterValue(TEXT("Color"), Other->PortalColor);
					Rune->SetBrushFromMaterial(Material);
				}
				Rune->SetDesiredSizeOverride(FVector2D(40.f, 50.f));
				Row->AddChildToHorizontalBox(Rune)->SetPadding(FMargin(3.f, 4.f));
			}
			UHorizontalBoxSlot* ButtonSlot = Row->AddChildToHorizontalBox(
				MakeButton(NSLOCTEXT("SpellForge", "BookSet", "Set marks"), Code));
			ButtonSlot->SetPadding(FMargin(22.f, 0.f, 0.f, 0.f));
			ButtonSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
	UVerticalBoxSlot* CloseSlot = List->AddChildToVerticalBox(MakeButton(FText::FromString(USFSettingsSubsystem::Get(this)
		? USFSettingsSubsystem::Get(this)->FormatKeyHints(TEXT("Close  [E]")) : FString(TEXT("Close  [E]"))), 0));
	CloseSlot->SetPadding(FMargin(0.f, 16.f, 0.f, 0.f));
	CloseSlot->SetHorizontalAlignment(HAlign_Center);
}

void USFPortalBookWidget::Choose(int32 Code)
{
	if (Code > 0 && IsValid(Portal))
	{
		Portal->SetDialCode(Code);
	}
	Close();
}

void USFPortalBookWidget::Close()
{
	if (APlayerController* Player = GetOwningPlayer())
	{
		Player->SetInputMode(FInputModeGameOnly());
		Player->bShowMouseCursor = false;
	}
	RemoveFromParent();
}

FReply USFPortalBookWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (!InKeyEvent.IsRepeat() && (InKeyEvent.GetKey() == (USFSettingsSubsystem::Get(this) ? USFSettingsSubsystem::Get(this)->GetKey(SFKey::Interact) : EKeys::E)
		|| InKeyEvent.GetKey() == EKeys::Escape))
	{
		Close();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}
