#include "SFLoadingBackgroundWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

namespace
{
	/** Écran de référence des positions et des tailles. */
	const FVector2D ReferenceScreen(1920.f, 1080.f);
}

/** Ajoute un widget à un canvas, ancré en proportion de l'écran pour suivre tous les formats. */
void USFLoadingBackgroundWidget::Place(UCanvasPanel* Canvas, UWidget* Widget, const FVector2D& Position, const FVector2D& Size) const
{
	UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Widget);
	const FVector2D Anchor = Position / ReferenceScreen;
	CanvasSlot->SetAnchors(FAnchors(Anchor.X, Anchor.Y));
	CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	CanvasSlot->SetPosition(FVector2D::ZeroVector);
	if (Size.IsZero())
	{
		CanvasSlot->SetAutoSize(true);
	}
	else
	{
		CanvasSlot->SetSize(Size);
	}
}

/** Une place est libre si elle évite le cercle, les titres et les autres runes. */
bool USFLoadingBackgroundWidget::IsRuneSpotFree(const FVector2D& Position, const TArray<FVector2D>& Used) const
{
	if (FVector2D::Distance(Position, CircleCenter) < CircleClearRadius)
	{
		return false;
	}
	if (Position.X > TitleClearArea.X && Position.Y > TitleClearArea.Y && Position.X < TitleClearArea.Z && Position.Y < TitleClearArea.W)
	{
		return false;
	}
	for (const FVector2D& Other : Used)
	{
		if (FVector2D::Distance(Position, Other) < RuneSpacing)
		{
			return false;
		}
	}
	return true;
}

/** Tire une rune au hasard. */
FText USFLoadingBackgroundWidget::RandomRune() const
{
	return RuneGlyphs.IsEmpty() ? FText::GetEmpty() : FText::FromString(FString::Chr(RuneGlyphs[FMath::RandRange(0, RuneGlyphs.Len() - 1)]));
}

/** Crée les runes fantômes. Le nombre d'essais est borné : un écart trop grand donne moins de runes, sans boucle infinie. */
void USFLoadingBackgroundWidget::BuildRunes()
{
	UCanvasPanel* Canvas = Cast<UCanvasPanel>(GetWidgetFromName(TEXT("RunesFantomes")));
	if (!Canvas)
	{
		return;
	}
	TArray<FVector2D> Used;
	const float Margin = 75.f;
	for (int32 Try = 0; Try < 5000 && Used.Num() < RuneCount; ++Try)
	{
		const FVector2D Position(FMath::FRandRange(Margin, ReferenceScreen.X - Margin), FMath::FRandRange(Margin, ReferenceScreen.Y - Margin));
		if (!IsRuneSpotFree(Position, Used))
		{
			continue;
		}
		Used.Add(Position);
		const int32 FontSize = FMath::RandRange(RuneFontSizes.X, FMath::Max(RuneFontSizes.X, RuneFontSizes.Y));

		UImage* Halo = WidgetTree->ConstructWidget<UImage>();
		Halo->SetBrushFromTexture(HaloTexture);
		Halo->SetColorAndOpacity(HaloColor);
		Halo->SetRenderOpacity(0.f);
		Place(Canvas, Halo, Position, FVector2D(FontSize * HaloScale, FontSize * HaloScale));
		Halos.Add(Halo);

		UTextBlock* Rune = WidgetTree->ConstructWidget<UTextBlock>();
		FSlateFontInfo Font = RuneFont;
		Font.Size = FontSize;
		Rune->SetFont(Font);
		Rune->SetColorAndOpacity(FSlateColor(RuneColor));
		Rune->SetText(RandomRune());
		Rune->SetRenderTransformAngle(FMath::FRandRange(-RuneMaxTilt, RuneMaxTilt));
		Rune->SetRenderOpacity(0.f);
		Place(Canvas, Rune, Position, FVector2D::ZeroVector);
		Runes.Add(Rune);
		RuneCycles.Add(0);
	}
}

/** Crée les poussières lumineuses. */
void USFLoadingBackgroundWidget::BuildMotes()
{
	UCanvasPanel* Canvas = Cast<UCanvasPanel>(GetWidgetFromName(TEXT("Poussieres")));
	if (!Canvas || !MoteTexture)
	{
		return;
	}
	for (int32 Index = 0; Index < MoteCount; ++Index)
	{
		UImage* Mote = WidgetTree->ConstructWidget<UImage>();
		Mote->SetBrushFromTexture(MoteTexture);
		Mote->SetColorAndOpacity(MoteColors.Num() > 0 ? MoteColors[FMath::RandRange(0, MoteColors.Num() - 1)] : FLinearColor::White);
		Mote->SetRenderOpacity(0.f);
		// Les petites poussières sont plus nombreuses que les grosses.
		const float Size = FMath::Lerp(MoteSizes.X, MoteSizes.Y, FMath::Square(FMath::FRand()));
		Place(Canvas, Mote, FVector2D(FMath::FRandRange(0.f, ReferenceScreen.X), FMath::FRandRange(0.f, ReferenceScreen.Y)), FVector2D(Size, Size));
		Motes.Add(Mote);
		MoteTiming.Add(FVector2D(FMath::FRand(), FMath::RandRange(0, 2) == 0 ? 2.f : 1.f));
	}
}

/** Event : crée les éléments animés une seule fois, même si l'écran est ré-ajouté après le changement de niveau. */
void USFLoadingBackgroundWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	BuildRunes();
	BuildMotes();
}

/** Anime la dérive d'une couche de brume. */
void USFLoadingBackgroundWidget::DriftMist(FName Name, float Direction, float Phase)
{
	if (UWidget* Mist = GetWidgetFromName(Name))
	{
		const float Angle = Elapsed / FMath::Max(MistPeriodSeconds, 0.1f) * UE_TWO_PI;
		Mist->SetRenderTranslation(FVector2D(MistDrift.X * 0.5f * FMath::Sin(Angle * Direction + Phase), MistDrift.Y * 0.5f * FMath::Cos(Angle + Phase)));
	}
}

/** Event : anime le fond. */
void USFLoadingBackgroundWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	// Temps borné : un à-coup du chargement ne fait pas sauter l'animation.
	Elapsed += FMath::Min(InDeltaTime, 0.05f);

	DriftMist(TEXT("BrumeA"), 1.f, 0.f);
	DriftMist(TEXT("BrumeB"), -1.f, 1.7f);

	// Runes : apparition, légère montée puis disparition, décalées les unes des autres.
	const float Visible = FMath::Clamp(RuneVisiblePortion, 0.05f, 1.f);
	for (int32 Index = 0; Index < Runes.Num(); ++Index)
	{
		const float Time = Elapsed / FMath::Max(RuneCycleSeconds, 0.1f) + FMath::Frac(Index * 0.618f);
		const float Progress = FMath::Frac(Time);
		const int32 Cycle = FMath::FloorToInt(Time);
		if (Cycle != RuneCycles[Index] && Progress >= Visible)
		{
			// La rune est invisible : on peut changer de glyphe.
			RuneCycles[Index] = Cycle;
			Runes[Index]->SetText(RandomRune());
		}
		const float Strength = Progress < Visible ? FMath::Pow(FMath::Sin(Progress / Visible * UE_PI), 1.5f) : 0.f;
		const FVector2D Offset(0.f, -RuneRise * Progress);
		Runes[Index]->SetRenderOpacity(Strength);
		Runes[Index]->SetRenderTranslation(Offset);
		Halos[Index]->SetRenderOpacity(Strength);
		Halos[Index]->SetRenderTranslation(Offset);
	}

	// Poussières : montée en boucle avec fondu aux deux extrémités.
	for (int32 Index = 0; Index < Motes.Num(); ++Index)
	{
		const float Progress = FMath::Frac(Elapsed / FMath::Max(MoteCycleSeconds, 0.1f) * MoteTiming[Index].Y + MoteTiming[Index].X);
		Motes[Index]->SetRenderOpacity(FMath::Sin(Progress * UE_PI));
		Motes[Index]->SetRenderTranslation(FVector2D(
			MoteSway * FMath::Sin(Elapsed + MoteTiming[Index].X * 9.f),
			-MoteRise * Progress));
	}
}
