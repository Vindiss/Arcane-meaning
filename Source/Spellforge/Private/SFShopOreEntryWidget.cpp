#include "SFShopOreEntryWidget.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"

/** Remplit la ligne : nom de l'article, minerai, progression « livré / requis » et barre. */
void USFShopOreEntryWidget::SetEntry(const FSFShopObjectiveEntry& Entry)
{
	// La quantité affichée ne dépasse jamais l'objectif (le total cumulé peut être plus grand).
	const int32 Shown = FMath::Min(Entry.Delivered, Entry.Required);
	const bool bComplete = Entry.bUnlocked || Entry.Delivered >= Entry.Required;

	if (ItemNameText)
	{
		ItemNameText->SetText(Entry.ItemName);
	}
	if (OreNameText)
	{
		OreNameText->SetText(FText::FromName(Entry.OreType));
	}
	if (PurityText)
	{
		// Seules les géodes qui atteignent cette pureté comptent ; sans seuil, la ligne est masquée.
		PurityText->SetVisibility(Entry.MinPurity > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		PurityText->SetText(FText::Format(NSLOCTEXT("SFShop", "MinPurity", "Pureté {0}/10 ou plus"), FText::AsNumber(Entry.MinPurity)));
	}
	if (ProgressText)
	{
		ProgressText->SetText(FText::Format(NSLOCTEXT("SFShop", "OreProgress", "{0} / {1}"),
			FText::AsNumber(Shown), FText::AsNumber(Entry.Required)));
	}
	if (ProgressBar)
	{
		ProgressBar->SetPercent(Entry.Required > 0 ? static_cast<float>(Shown) / Entry.Required : 1.f);
		ProgressBar->SetFillColorAndOpacity(bComplete ? CompleteColor : PendingColor);
	}
	OnEntryApplied(bComplete);
}
