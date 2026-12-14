// SpellForge - écran de choix de la sauvegarde.

#include "UI/SFSaveSlotsWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UI/SFUIText.h"

namespace
{
	/**
	 * Crée un texte d'une taille et d'une couleur données.
	 * @param Tree   Arbre du widget propriétaire.
	 * @param Size   Taille de police.
	 * @param Color  Couleur.
	 * @return Texte créé.
	 */
	UTextBlock* MakeText(UWidgetTree* Tree, int32 Size, const FLinearColor& Color)
	{
		UTextBlock* Text = Tree->ConstructWidget<UTextBlock>();
		FSlateFontInfo Font = Text->GetFont();
		Font.Size = Size;
		Text->SetFont(Font);
		Text->SetColorAndOpacity(FSlateColor(Color));
		return Text;
	}

	/**
	 * S'assure qu'un widget créé sans Blueprint possède un arbre.
	 * @param Widget  Widget à préparer.
	 * @param Tree    Propriété WidgetTree du widget.
	 */
	void EnsureTree(UUserWidget* Widget, TObjectPtr<UWidgetTree>& Tree)
	{
		if (!Tree)
		{
			Tree = NewObject<UWidgetTree>(Widget, TEXT("WidgetTree"), RF_Transient);
		}
	}
}

bool USFSaveSlotEntry::Initialize()
{
	const bool bResult = Super::Initialize();
	if (bResult && !IsTemplate() && (!WidgetTree || !WidgetTree->RootWidget))
	{
		EnsureTree(this, WidgetTree);
		BuildLayout();
	}
	return bResult;
}

void USFSaveSlotEntry::BuildLayout()
{
	USizeBox* Root = WidgetTree->ConstructWidget<USizeBox>();
	Root->SetWidthOverride(820.f);
	Root->SetMinDesiredHeight(96.f);
	WidgetTree->RootWidget = Root;

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	Root->AddChild(Row);

	MainButton = WidgetTree->ConstructWidget<UButton>();
	UHorizontalBoxSlot* MainSlot = Row->AddChildToHorizontalBox(MainButton);
	MainSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	UVerticalBox* Lines = WidgetTree->ConstructWidget<UVerticalBox>();
	MainButton->AddChild(Lines);
	TitleText = MakeText(WidgetTree, 24, FLinearColor::Black);
	Lines->AddChildToVerticalBox(TitleText);
	MoneyText = MakeText(WidgetTree, 16, FLinearColor::Black);
	Lines->AddChildToVerticalBox(MoneyText);
	TimeText = MakeText(WidgetTree, 14, FLinearColor::Black);
	Lines->AddChildToVerticalBox(TimeText);

	USizeBox* DeleteSize = WidgetTree->ConstructWidget<USizeBox>();
	DeleteSize->SetWidthOverride(150.f);
	Row->AddChildToHorizontalBox(DeleteSize)->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));
	DeleteButton = WidgetTree->ConstructWidget<UButton>();
	DeleteSize->AddChild(DeleteButton);
	DeleteText = MakeText(WidgetTree, 16, FLinearColor::Black);
	DeleteButton->AddChild(DeleteText);
}

void USFSaveSlotEntry::NativeConstruct()
{
	Super::NativeConstruct();
	if (MainButton)
	{
		MainButton->OnClicked.AddUniqueDynamic(this, &USFSaveSlotEntry::HandleMainClicked);
	}
	if (DeleteButton)
	{
		DeleteButton->OnClicked.AddUniqueDynamic(this, &USFSaveSlotEntry::HandleDeleteClicked);
		DeleteButton->OnUnhovered.AddUniqueDynamic(this, &USFSaveSlotEntry::HandleDeleteUnhovered);
	}
}

void USFSaveSlotEntry::SetSlotInfo(const FSFSaveSlotInfo& Info)
{
	SlotIndex = Info.SlotIndex;
	bConfirmDelete = false;
	if (!TitleText)
	{
		return;
	}

	const bool bDetails = Info.bExists && Info.bReadable;
	const FText Number = FText::AsNumber(Info.SlotIndex + 1);
	if (!Info.bExists)
	{
		TitleText->SetText(SFUIText::Get(TEXT("Slots.NewGame")));
	}
	else if (!Info.bReadable)
	{
		TitleText->SetText(SFUIText::Get(TEXT("Slots.Unreadable")));
	}
	else
	{
		TitleText->SetText(FText::Format(SFUIText::Get(TEXT("Slots.Number")), Number));
		MoneyText->SetText(FText::Format(SFUIText::Get(TEXT("Slots.Money")),
			FText::AsNumber(Info.Money), FText::AsNumber(Info.TotalMoneyEarned)));
		const int32 Minutes = FMath::FloorToInt32(Info.PlayTimeSeconds / 60.f);
		TimeText->SetText(FText::Format(SFUIText::Get(TEXT("Slots.Time")),
			FText::AsNumber(Minutes / 60), FText::AsNumber(Minutes % 60), FText::AsDateTime(Info.SavedAtUtc, EDateTimeStyle::Short, EDateTimeStyle::Short)));
	}

	const ESlateVisibility DetailVisibility = bDetails ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;
	MoneyText->SetVisibility(DetailVisibility);
	TimeText->SetVisibility(DetailVisibility);

	// Une sauvegarde illisible ne peut pas être reprise : elle serait remplacée par une partie vierge.
	MainButton->SetIsEnabled(!Info.bExists || Info.bReadable);
	DeleteButton->SetVisibility(Info.bExists ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	DeleteText->SetText(SFUIText::Get(TEXT("Slots.Delete")));
}

void USFSaveSlotEntry::HandleMainClicked()
{
	OnChosen.ExecuteIfBound(SlotIndex);
}

void USFSaveSlotEntry::HandleDeleteClicked()
{
	if (!bConfirmDelete)
	{
		bConfirmDelete = true;
		DeleteText->SetText(SFUIText::Get(TEXT("Slots.ConfirmDelete")));
		return;
	}
	bConfirmDelete = false;
	OnDeleteConfirmed.ExecuteIfBound(SlotIndex);
}

void USFSaveSlotEntry::HandleDeleteUnhovered()
{
	bConfirmDelete = false;
	if (DeleteText)
	{
		DeleteText->SetText(SFUIText::Get(TEXT("Slots.Delete")));
	}
}

USFSaveSlotsWidget::USFSaveSlotsWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	GameLevel = TSoftObjectPtr<UWorld>(FSoftObjectPath(TEXT("/Game/70_environment/LVL/LVL_Mine.LVL_Mine")));
}

bool USFSaveSlotsWidget::Initialize()
{
	const bool bResult = Super::Initialize();
	if (bResult && !IsTemplate() && (!WidgetTree || !WidgetTree->RootWidget))
	{
		EnsureTree(this, WidgetTree);
		BuildLayout();
	}
	return bResult;
}

void USFSaveSlotsWidget::BuildLayout()
{
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Root;

	// Fond plein écran, qui masque aussi le menu principal.
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor(0.01f, 0.01f, 0.015f, 0.97f));
	Background->SetHorizontalAlignment(HAlign_Center);
	Background->SetVerticalAlignment(VAlign_Center);
	UCanvasPanelSlot* BackgroundSlot = Root->AddChildToCanvas(Background);
	BackgroundSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	BackgroundSlot->SetOffsets(FMargin(0.f));

	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
	Background->SetContent(Box);

	UTextBlock* Title = MakeText(WidgetTree, 34, FLinearColor::White);
	Title->SetText(SFUIText::Get(TEXT("Slots.Title")));
	UVerticalBoxSlot* TitleSlot = Box->AddChildToVerticalBox(Title);
	TitleSlot->SetHorizontalAlignment(HAlign_Center);
	TitleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 24.f));

	const USFSaveSubsystem* Save = GetSave();
	const int32 Count = Save ? Save->GetSlotCount() : 0;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		USFSaveSlotEntry* Entry = WidgetTree->ConstructWidget<USFSaveSlotEntry>();
		Box->AddChildToVerticalBox(Entry)->SetPadding(FMargin(0.f, 8.f));
		Entries.Add(Entry);
	}

	BackButton = WidgetTree->ConstructWidget<UButton>();
	UTextBlock* BackText = MakeText(WidgetTree, 18, FLinearColor::Black);
	BackText->SetText(SFUIText::Get(TEXT("Options.Back")));
	BackButton->AddChild(BackText);
	UVerticalBoxSlot* BackSlot = Box->AddChildToVerticalBox(BackButton);
	BackSlot->SetHorizontalAlignment(HAlign_Center);
	BackSlot->SetPadding(FMargin(0.f, 24.f, 0.f, 0.f));
}

void USFSaveSlotsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	for (USFSaveSlotEntry* Entry : Entries)
	{
		Entry->OnChosen.BindUObject(this, &USFSaveSlotsWidget::HandleSlotChosen);
		Entry->OnDeleteConfirmed.BindUObject(this, &USFSaveSlotsWidget::HandleSlotDeleteConfirmed);
	}
	if (BackButton)
	{
		BackButton->OnClicked.AddUniqueDynamic(this, &USFSaveSlotsWidget::HandleBackClicked);
	}
	Refresh();
}

void USFSaveSlotsWidget::Refresh()
{
	if (const USFSaveSubsystem* Save = GetSave())
	{
		for (int32 Index = 0; Index < Entries.Num(); ++Index)
		{
			Entries[Index]->SetSlotInfo(Save->GetSlotInfo(Index));
		}
	}
}

USFSaveSubsystem* USFSaveSlotsWidget::GetSave() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<USFSaveSubsystem>() : nullptr;
}

void USFSaveSlotsWidget::HandleSlotChosen(int32 SlotIndex)
{
	USFSaveSubsystem* Save = GetSave();
	if (!Save || !Save->OpenSlot(SlotIndex))
	{
		return;
	}
	Save->SetAutoSaveEnabled(true);
	if (APlayerController* Player = GetOwningPlayer())
	{
		Player->SetShowMouseCursor(false);
		Player->SetInputMode(FInputModeGameOnly());
	}
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, GameLevel);
}

void USFSaveSlotsWidget::HandleSlotDeleteConfirmed(int32 SlotIndex)
{
	if (USFSaveSubsystem* Save = GetSave())
	{
		Save->DeleteSlot(SlotIndex);
		Refresh();
	}
}

void USFSaveSlotsWidget::HandleBackClicked()
{
	Close();
}

void USFSaveSlotsWidget::Close()
{
	OnClosed.Broadcast();
	RemoveFromParent();
}
