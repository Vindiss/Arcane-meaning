// SpellForge - effet écran de brûlure (sf-08).

#include "UI/SFBurnOverlayWidget.h"

#include "Blueprint/WidgetBlueprintLibrary.h"

void USFBurnOverlayWidget::SetBurnLevel(ESFBurnLevel Level)
{
	BurnLevel = Level;
	SetVisibility(Level == ESFBurnLevel::None ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

int32 USFBurnOverlayWidget::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const int32 Layer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled) + 1;
	if (BurnLevel == ESFBurnLevel::None)
	{
		return Layer;
	}

	const bool bStanding = BurnLevel == ESFBurnLevel::Standing;
	const float Opacity = bStanding ? StandingOpacity : ContactOpacity;
	const float Thickness = bStanding ? StandingThickness : ContactThickness;
	const FVector2D Size = AllottedGeometry.GetLocalSize();

	// Dégradé approché par des cadres emboîtés, de plus en plus transparents vers le centre.
	constexpr int32 Steps = 24;
	const float Width = FMath::Min(Size.X, Size.Y) * Thickness / Steps;
	FPaintContext Context(AllottedGeometry, MyCullingRect, OutDrawElements, Layer, InWidgetStyle, bParentEnabled);
	for (int32 Step = 0; Step < Steps; ++Step)
	{
		const float Inset = (Step + 0.5f) * Width;
		const FLinearColor Color = BurnColor.CopyWithNewOpacity(Opacity * FMath::Square(1.f - static_cast<float>(Step) / Steps));
		const float Left = Inset, Right = Size.X - Inset, Top = Inset, Bottom = Size.Y - Inset;
		auto Line = [&](const FVector2D& From, const FVector2D& To)
		{
			UWidgetBlueprintLibrary::DrawLine(Context, From, To, Color, false, Width);
		};
		// Les bords verticaux s'arrêtent avant les horizontaux pour ne pas doubler l'opacité des coins.
		Line(FVector2D(Left - Width * 0.5f, Top), FVector2D(Right + Width * 0.5f, Top));
		Line(FVector2D(Left - Width * 0.5f, Bottom), FVector2D(Right + Width * 0.5f, Bottom));
		Line(FVector2D(Left, Top + Width * 0.5f), FVector2D(Left, Bottom - Width * 0.5f));
		Line(FVector2D(Right, Top + Width * 0.5f), FVector2D(Right, Bottom - Width * 0.5f));
	}
	return Layer;
}
