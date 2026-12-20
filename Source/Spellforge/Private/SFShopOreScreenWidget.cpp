#include "SFShopOreScreenWidget.h"
#include "SFShopOreEntryWidget.h"
#include "SFShopOreHopper.h"
#include "SFShopSlot.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/TextBlock.h"

/** Relie l'écran au chaudron qui l'affiche ; affiche aussitôt l'objectif en cours. */
void USFShopOreScreenWidget::SetHopper(ASFShopOreHopper* InHopper)
{
	if (ASFShopOreHopper* Old = Hopper.Get())
	{
		Old->OnObjectiveChanged.RemoveDynamic(this, &USFShopOreScreenWidget::HandleObjectiveChanged);
	}
	Hopper = InHopper;
	if (InHopper)
	{
		InHopper->OnObjectiveChanged.AddUniqueDynamic(this, &USFShopOreScreenWidget::HandleObjectiveChanged);
	}
	Refresh();
}

/** Event : se désabonne du chaudron. */
void USFShopOreScreenWidget::NativeDestruct()
{
	if (ASFShopOreHopper* Old = Hopper.Get())
	{
		Old->OnObjectiveChanged.RemoveDynamic(this, &USFShopOreScreenWidget::HandleObjectiveChanged);
	}
	Super::NativeDestruct();
}

/** Event : l'objectif ou sa progression a changé. */
void USFShopOreScreenWidget::HandleObjectiveChanged()
{
	Refresh();
}

/** Fait défiler la liste (pixels, positif vers le bas). */
void USFShopOreScreenWidget::ScrollList(float Delta)
{
	if (EntryList)
	{
		EntryList->SetScrollOffset(FMath::Max(0.f, EntryList->GetScrollOffset() + Delta));
	}
}

/** Recrée les lignes dans la ScrollBox et prévient le Blueprint. */
void USFShopOreScreenWidget::Refresh()
{
	const ASFShopOreHopper* Owner = Hopper.Get();
	const TArray<FSFShopObjectiveEntry> Entries = Owner ? Owner->GetCurrentEntries() : TArray<FSFShopObjectiveEntry>();

	if (CurrentItemText)
	{
		const ASFShopSlot* Current = Owner ? Owner->GetCurrentObjective() : nullptr;
		CurrentItemText->SetText(Current ? Current->ItemName : AllDoneText);
	}
	if (EntryList && EntryWidgetClass)
	{
		// La position de défilement est conservée malgré la reconstruction des lignes.
		const float Offset = EntryList->GetScrollOffset();
		EntryList->ClearChildren();
		for (const FSFShopObjectiveEntry& Entry : Entries)
		{
			if (USFShopOreEntryWidget* Row = CreateWidget<USFShopOreEntryWidget>(this, EntryWidgetClass))
			{
				Row->SetEntry(Entry);
				// Espace vertical entre deux lignes pour qu'elles ne se chevauchent pas.
				if (UScrollBoxSlot* RowSlot = Cast<UScrollBoxSlot>(EntryList->AddChild(Row)))
				{
					RowSlot->SetPadding(FMargin(0.f, 0.f, 0.f, RowSpacing));
				}
			}
		}
		EntryList->SetScrollOffset(Offset);
	}
	OnEntriesRefreshed(Entries);
}
