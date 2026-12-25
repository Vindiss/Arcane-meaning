#include "SFLoadingWidget.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Materials/MaterialInstanceDynamic.h"

/** Affiche le nom de la destination et le texte d'état. */
void USFLoadingWidget::Setup(const FText& Title)
{
	if (UTextBlock* Block = Cast<UTextBlock>(GetWidgetFromName(TEXT("TitreText"))))
	{
		Block->SetText(Title);
	}
	if (UTextBlock* Block = Cast<UTextBlock>(GetWidgetFromName(TEXT("StatutText"))))
	{
		Block->SetText(StatusText);
	}
	OrientRunes();
	SetProgress(0.f);
	SetFade(0.f, 0.f);
}

/** Oriente chaque rune selon sa place autour du centre. */
void USFLoadingWidget::OrientRunes()
{
	UPanelWidget* Runes = Cast<UPanelWidget>(GetWidgetFromName(TEXT("CercleRunes")));
	if (!Runes)
	{
		return;
	}
	for (int32 Index = 0; Index < Runes->GetChildrenCount(); ++Index)
	{
		UWidget* Rune = Runes->GetChildAt(Index);
		if (const UCanvasPanelSlot* RuneSlot = Cast<UCanvasPanelSlot>(Rune->Slot))
		{
			const FVector2D Position = RuneSlot->GetPosition();
			Rune->SetRenderTransformAngle(FMath::RadiansToDegrees(FMath::Atan2(Position.X, -Position.Y)) + RuneAngleOffset);
		}
	}
}

/** Remplit l'anneau. */
void USFLoadingWidget::SetProgress(float Progress)
{
	if (UImage* Ring = Cast<UImage>(GetWidgetFromName(TEXT("Anneau"))))
	{
		if (UMaterialInstanceDynamic* Material = Ring->GetDynamicMaterial())
		{
			Material->SetScalarParameterValue(TEXT("Progress"), FMath::Clamp(Progress, 0.f, 1.f));
		}
	}
}

/** Règle l'opacité de l'écran et l'éclat de fin. */
void USFLoadingWidget::SetFade(float Opacity, float Burst)
{
	SetRenderOpacity(FMath::Clamp(Opacity, 0.f, 1.f));
	if (UWidget* Flash = GetWidgetFromName(TEXT("Eclat")))
	{
		Flash->SetRenderOpacity(FMath::Clamp(Burst, 0.f, 1.f));
		const float Scale = 0.6f + Burst;
		Flash->SetRenderScale(FVector2D(Scale, Scale));
	}
}

/** Fait tourner le widget nommé. */
void USFLoadingWidget::Spin(FName Name, float Degrees)
{
	if (UWidget* Widget = GetWidgetFromName(Name))
	{
		Widget->SetRenderTransformAngle(FMath::Fmod(Widget->GetRenderTransformAngle() + Degrees, 360.f));
	}
}

/** Event : anime le cercle d'invocation. */
void USFLoadingWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	// Temps borné : un à-coup du chargement ne fait pas sauter les cercles.
	const float Delta = FMath::Min(InDeltaTime, 0.05f);
	Elapsed += Delta;
	Spin(TEXT("CercleExterieur"), OuterDegreesPerSecond * Delta);
	Spin(TEXT("CercleRunes"), RunesDegreesPerSecond * Delta);
	Spin(TEXT("Sceau"), SealDegreesPerSecond * Delta);
	if (UWidget* Heart = GetWidgetFromName(TEXT("Coeur")))
	{
		Heart->SetRenderOpacity(0.65f + 0.35f * FMath::Sin(Elapsed * PulseSpeed));
	}

	SinceRune += Delta;
	UPanelWidget* Runes = Cast<UPanelWidget>(GetWidgetFromName(TEXT("CercleRunes")));
	if (Runes && RuneChangeSeconds > 0.f && SinceRune >= RuneChangeSeconds && !RuneGlyphs.IsEmpty() && Runes->GetChildrenCount() > 0)
	{
		SinceRune = 0.f;
		if (UTextBlock* Block = Cast<UTextBlock>(Runes->GetChildAt(FMath::RandRange(0, Runes->GetChildrenCount() - 1))))
		{
			Block->SetText(FText::FromString(FString::Chr(RuneGlyphs[FMath::RandRange(0, RuneGlyphs.Len() - 1)])));
		}
	}
}
