#include "SFShopOreEntryWidget.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/TextBlock.h"

/** Constructeur : noms français par défaut des minerais connus (modifiables dans les Class Defaults). */
USFShopOreEntryWidget::USFShopOreEntryWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	OreDisplays.Add(TEXT("Coal")).DisplayName = NSLOCTEXT("SFShop", "OreCoal", "Charbon");
	OreDisplays.Add(TEXT("Iron")).DisplayName = NSLOCTEXT("SFShop", "OreIron", "Fer");
}

/** Envoie la progression affichée au matériau de l'anneau. */
void USFShopOreEntryWidget::ApplyRing(float Percent)
{
	if (RingMaterial)
	{
		RingMaterial->SetScalarParameterValue(RingPercentParameter, Percent);
	}
}

/** Fait monter l'anneau depuis l'ancienne progression jusqu'à la nouvelle. */
void USFShopOreEntryWidget::PlayFillFrom(float FromPercent)
{
	StartPercent = FMath::Clamp(FromPercent, 0.f, 1.f);
	FillTime = FillSeconds > 0.f ? 0.f : -1.f;
	ApplyRing(FillTime < 0.f ? TargetPercent : StartPercent);
}

/** Event : anime le remplissage de l'anneau. */
void USFShopOreEntryWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (FillTime >= 0.f)
	{
		FillTime += InDeltaTime;
		const float Alpha = FMath::Clamp(FillTime / FillSeconds, 0.f, 1.f);
		ApplyRing(FMath::InterpEaseInOut(StartPercent, TargetPercent, Alpha, 2.f));
		if (Alpha >= 1.f)
		{
			FillTime = -1.f;
		}
	}
}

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
	const FSFShopOreDisplay* Display = OreDisplays.Find(Entry.OreType);
	if (OreNameText)
	{
		OreNameText->SetText(Display && !Display->DisplayName.IsEmpty() ? Display->DisplayName : FText::FromName(Entry.OreType));
	}
	if (OreIcon)
	{
		UTexture2D* Icon = Display && Display->Icon ? Display->Icon.Get() : FallbackIcon.Get();
		if (Icon)
		{
			OreIcon->SetBrushFromTexture(Icon);
		}
	}
	if (PurityBadge)
	{
		PurityBadge->SetVisibility(Entry.MinPurity > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (CheckImage)
	{
		CheckImage->SetVisibility(bComplete ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	TargetPercent = Entry.Required > 0 ? static_cast<float>(Shown) / Entry.Required : 1.f;
	FillTime = -1.f;
	if (RingImage)
	{
		RingMaterial = RingImage->GetDynamicMaterial();
		if (RingMaterial)
		{
			RingMaterial->SetVectorParameterValue(RingColorParameter, bComplete ? CompleteColor : PendingColor);
		}
		ApplyRing(TargetPercent);
	}
	if (PurityText)
	{
		// Seules les géodes qui atteignent cette pureté comptent ; sans seuil, la ligne est masquée.
		PurityText->SetVisibility(Entry.MinPurity > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		PurityText->SetText(FText::Format(NSLOCTEXT("SFShop", "MinPurityShort", "Pur {0}+"), FText::AsNumber(Entry.MinPurity)));
	}
	if (ProgressText)
	{
		ProgressText->SetText(FText::Format(bComplete ? CompletedFormat : NSLOCTEXT("SFShop", "OreProgress", "{0} / {1}"),
			FText::AsNumber(Shown), FText::AsNumber(Entry.Required)));
		ProgressText->SetColorAndOpacity(FSlateColor(bComplete ? CompleteColor : PendingColor));
	}
	if (ProgressBar)
	{
		ProgressBar->SetPercent(Entry.Required > 0 ? static_cast<float>(Shown) / Entry.Required : 1.f);
		ProgressBar->SetFillColorAndOpacity(bComplete ? CompleteColor : PendingColor);
	}
	OnEntryApplied(bComplete);
}
