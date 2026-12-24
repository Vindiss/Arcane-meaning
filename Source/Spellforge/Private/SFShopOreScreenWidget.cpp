#include "SFShopOreScreenWidget.h"
#include "SFShopOreEntryWidget.h"
#include "SFShopOreHopper.h"
#include "SFShopSlot.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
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

/** Constructeur : forme par défaut des points de repère (un rond). */
USFShopOreScreenWidget::USFShopOreScreenWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	DotBrush.DrawAs = ESlateBrushDrawType::RoundedBox;
	DotBrush.OutlineSettings.RoundingType = ESlateBrushRoundingType::HalfHeightRadius;
	DotBrush.ImageSize = FVector2D(18.f, 18.f);
}

/** Vrai s'il y a plus de minerais que de places visibles. */
bool USFShopOreScreenWidget::IsCarousel() const
{
	return Cards.Num() > VisibleCount;
}

/** Lance un glissement d'un cran. */
void USFShopOreScreenWidget::StartSlide(int32 Direction)
{
	SlideStart = static_cast<float>(FMath::RoundToInt(Scroll));
	SlideDirection = Direction >= 0 ? 1 : -1;
	SlideTime = 0.f;
}

/** Avance ou recule le carrousel d'un cercle. */
void USFShopOreScreenWidget::ScrollList(float Delta)
{
	if (IsCarousel() && SlideTime < 0.f && Delta != 0.f)
	{
		StartSlide(Delta > 0.f ? 1 : -1);
	}
}

/** Event : fait avancer le carrousel (pause, puis glissement d'un cran vers la gauche, en boucle). */
void USFShopOreScreenWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!IsCarousel())
	{
		return;
	}
	if (SlideTime < 0.f)
	{
		PauseLeft -= InDeltaTime;
		if (PauseLeft <= 0.f)
		{
			StartSlide(1);
		}
		return;
	}
	SlideTime += InDeltaTime;
	const float Alpha = FMath::Clamp(SlideTime / FMath::Max(SlideSeconds, 0.05f), 0.f, 1.f);
	const float Count = static_cast<float>(Cards.Num());
	Scroll = FMath::Fmod(SlideStart + SlideDirection * FMath::SmoothStep(0.f, 1.f, Alpha) + Count, Count);
	if (Alpha >= 1.f)
	{
		SlideTime = -1.f;
		PauseLeft = PauseSeconds;
		Scroll = static_cast<float>(FMath::RoundToInt(Scroll) % Cards.Num());
		UpdateDots();
	}
	LayoutCards();
}

/** Place chaque cercle : centrés et fixes s'ils tiennent tous, sinon en boucle selon la position du carrousel. */
void USFShopOreScreenWidget::LayoutCards()
{
	const int32 Count = Cards.Num();
	for (int32 i = 0; i < Count; ++i)
	{
		UCanvasPanelSlot* CardSlot = Cards[i] ? Cast<UCanvasPanelSlot>(Cards[i]->Slot) : nullptr;
		if (!CardSlot)
		{
			continue;
		}
		float Position = (VisibleCount - Count) * 0.5f + i;
		if (IsCarousel())
		{
			// Rang par rapport au bord gauche ; la carte qui sort à gauche reste entre -1 et 0 avant de revenir à droite.
			Position = FMath::Fmod(i - Scroll + Count, static_cast<float>(Count));
			if (Position > Count - 1)
			{
				Position -= Count;
			}
		}
		CardSlot->SetPosition(FVector2D(Position * SlotWidth, 0.f));
	}
}

/** Colore les points de repère : ceux des cercles à l'écran sont allumés. */
void USFShopOreScreenWidget::UpdateDots()
{
	const int32 Count = Dots.Num();
	if (Count == 0)
	{
		return;
	}
	const int32 First = FMath::RoundToInt(Scroll) % Count;
	for (int32 i = 0; i < Count; ++i)
	{
		const bool bVisible = (i - First + Count) % Count < VisibleCount;
		Dots[i]->SetColorAndOpacity(bVisible ? ActiveDotColor : InactiveDotColor);
	}
}

/** Recrée les cercles, place le carrousel et prévient le Blueprint. */
void USFShopOreScreenWidget::Refresh()
{
	const ASFShopOreHopper* Owner = Hopper.Get();
	const TArray<FSFShopObjectiveEntry> Entries = Owner ? Owner->GetCurrentEntries() : TArray<FSFShopObjectiveEntry>();

	if (CurrentItemText)
	{
		const ASFShopSlot* Current = Owner ? Owner->GetCurrentObjective() : nullptr;
		CurrentItemText->SetText(Current ? Current->ItemName : AllDoneText);
	}

	// Cherche l'exigence qui vient de recevoir un minerai (même objectif, quantité livrée plus grande).
	const bool bSameObjective = Entries.Num() > 0 && ShownEntries.Num() == Entries.Num()
		&& Entries[0].SlotId == ShownEntries[0].SlotId;
	int32 Changed = INDEX_NONE;
	float PreviousPercent = 0.f;
	if (bSameObjective)
	{
		for (int32 i = 0; i < Entries.Num() && Changed == INDEX_NONE; ++i)
		{
			for (const FSFShopObjectiveEntry& Old : ShownEntries)
			{
				if (Old.OreType == Entries[i].OreType && Old.MinPurity == Entries[i].MinPurity
					&& Old.Required == Entries[i].Required && Entries[i].Delivered > Old.Delivered)
				{
					Changed = i;
					PreviousPercent = Old.Required > 0 ? static_cast<float>(Old.Delivered) / Old.Required : 1.f;
					break;
				}
			}
		}
	}
	ShownEntries = Entries;

	Cards.Reset();
	if (CarouselTrack && EntryWidgetClass)
	{
		CarouselTrack->ClearChildren();
		for (const FSFShopObjectiveEntry& Entry : Entries)
		{
			if (USFShopOreEntryWidget* Card = CreateWidget<USFShopOreEntryWidget>(this, EntryWidgetClass))
			{
				UCanvasPanelSlot* CardSlot = CarouselTrack->AddChildToCanvas(Card);
				CardSlot->SetSize(FVector2D(SlotWidth, SlotHeight));
				Card->SetEntry(Entry);
				Cards.Add(Card);
			}
		}
	}

	// Les minerais complets sont rangés à la fin : ils sont aussi plus discrets quand ça défile.
	for (int32 i = 0; i < Cards.Num(); ++i)
	{
		const bool bDim = IsCarousel() && Entries[i].Delivered >= Entries[i].Required;
		Cards[i]->SetRenderOpacity(bDim ? CompletedOpacity : 1.f);
		Cards[i]->SetRenderScale(FVector2D(bDim ? CompletedScale : 1.f));
	}

	// Nouvel objectif : on repart sur les manquants. Livraison : arrêt sur le cercle concerné.
	if (!bSameObjective || !IsCarousel())
	{
		Scroll = 0.f;
		SlideTime = -1.f;
		PauseLeft = PauseSeconds;
	}
	if (Cards.IsValidIndex(Changed))
	{
		if (IsCarousel())
		{
			Scroll = static_cast<float>((Changed - VisibleCount / 2 + Cards.Num()) % Cards.Num());
			SlideTime = -1.f;
			PauseLeft = FocusSeconds;
		}
		Cards[Changed]->PlayFillFrom(PreviousPercent);
	}

	// Un point par minerai, seulement quand tout ne tient pas à l'écran.
	Dots.Reset();
	if (DotsBox && WidgetTree)
	{
		DotsBox->ClearChildren();
		if (IsCarousel())
		{
			for (int32 i = 0; i < Cards.Num(); ++i)
			{
				UImage* Dot = WidgetTree->ConstructWidget<UImage>();
				Dot->SetBrush(DotBrush);
				DotsBox->AddChildToHorizontalBox(Dot)->SetPadding(FMargin(8.f, 0.f));
				Dots.Add(Dot);
			}
		}
	}
	UpdateDots();
	LayoutCards();
	OnEntriesRefreshed(Entries);
}
