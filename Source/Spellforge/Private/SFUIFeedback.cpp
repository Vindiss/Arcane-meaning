#include "SFUIFeedback.h"
#include "SFUIFeedbackStyle.h"
#include "SFSettingsSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/AudioComponent.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

/** Premier TextBlock trouvé sous un widget. */
static UTextBlock* SFFindLabel(UWidget* Widget)
{
	if (UTextBlock* Text = Cast<UTextBlock>(Widget))
	{
		return Text;
	}
	if (const UPanelWidget* Panel = Cast<UPanelWidget>(Widget))
	{
		for (int32 Index = 0; Index < Panel->GetChildrenCount(); ++Index)
		{
			if (UTextBlock* Text = SFFindLabel(Panel->GetChildAt(Index)))
			{
				return Text;
			}
		}
	}
	return nullptr;
}

/** Branche les Events du bouton. */
void USFUIButtonFx::Init(USFUIFeedback* InOwner, UButton* InButton)
{
	Owner = InOwner;
	Button = InButton;
	Label = SFFindLabel(InButton);
	if (Label)
	{
		BaseColor = Label->GetColorAndOpacity().GetSpecifiedColor();
	}
	Button->OnHovered.AddUniqueDynamic(this, &USFUIButtonFx::OnHovered);
	Button->OnUnhovered.AddUniqueDynamic(this, &USFUIButtonFx::OnUnhovered);
	Button->OnPressed.AddUniqueDynamic(this, &USFUIButtonFx::OnPressed);
	Button->OnReleased.AddUniqueDynamic(this, &USFUIButtonFx::OnReleased);
	Button->OnClicked.AddUniqueDynamic(this, &USFUIButtonFx::OnClicked);
}

/** Anime la taille et la couleur du texte. */
void USFUIButtonFx::Tick(float DeltaSeconds)
{
	if (!Button || !Owner)
	{
		return;
	}
	const USFUIFeedbackStyle* Style = Owner->GetStyle();
	HoverAlpha = FMath::FInterpTo(HoverAlpha, bHovered ? 1.f : 0.f, DeltaSeconds, Style->AnimSpeed);
	FlashTime = FMath::Max(0.f, FlashTime - DeltaSeconds);
	PulseTime = bPulsing ? PulseTime + DeltaSeconds : 0.f;

	const float Pulse = bPulsing ? 0.5f - 0.5f * FMath::Cos(PulseTime * Style->PulseSpeed) : 0.f;
	const float Flashing = Style->FlashDuration > 0.f ? FlashTime / Style->FlashDuration : 0.f;

	float Scale = FMath::Lerp(1.f, Style->HoverScale, HoverAlpha);
	if (bPressed)
	{
		Scale = Style->PressScale;
	}
	Scale += (Style->HoverScale - 1.f) * FMath::Max(Pulse, Flashing);
	Button->SetRenderScale(FVector2D(Owner->AreEffectsReduced() ? 1.f : Scale));

	if (Label)
	{
		const FLinearColor Hovered = FMath::Lerp(BaseColor, Style->HoverTextColor, HoverAlpha);
		Label->SetColorAndOpacity(FSlateColor(FMath::Lerp(Hovered, Style->FlashColor, FMath::Max(Pulse, Flashing))));
	}
}

/** Lance un éclat de couleur. */
void USFUIButtonFx::Flash()
{
	FlashTime = Owner ? Owner->GetStyle()->FlashDuration : 0.f;
}

/** Event : la souris entre sur le bouton. */
void USFUIButtonFx::OnHovered()
{
	bHovered = true;
	if (Owner)
	{
		Owner->Play(ESFUISound::Hover);
	}
}

/** Event : la souris quitte le bouton. */
void USFUIButtonFx::OnUnhovered()
{
	bHovered = false;
	bPressed = false;
}

/** Event : bouton enfoncé. */
void USFUIButtonFx::OnPressed()
{
	bPressed = true;
}

/** Event : bouton relâché. */
void USFUIButtonFx::OnReleased()
{
	bPressed = false;
}

/** Event : bouton cliqué, joue le son adapté à son nom. */
void USFUIButtonFx::OnClicked()
{
	if (!Owner || !Button)
	{
		return;
	}
	const FString Name = Button->GetName();
	ESFUISound Cue = ESFUISound::Click;
	if (Name.Contains(TEXT("Back")) || Name.Contains(TEXT("Quit")))
	{
		Cue = ESFUISound::Back;
	}
	else if (Name.Contains(TEXT("Tab")))
	{
		Cue = ESFUISound::Tab;
	}
	else if (Name.Contains(TEXT("KeyButton")))
	{
		Cue = ESFUISound::Capture;
	}
	Owner->Play(Cue);
}

/** Crée le gestionnaire et suit les boutons du widget. */
USFUIFeedback* USFUIFeedback::Create(UUserWidget* InOwner, USFUIFeedbackStyle* InStyle)
{
	USFUIFeedback* Feedback = NewObject<USFUIFeedback>(InOwner);
	Feedback->Style = InStyle;
	Feedback->AddTree(InOwner);
	return Feedback;
}

/** Suit tous les boutons d'un arbre de widget. */
void USFUIFeedback::AddTree(const UUserWidget* Tree)
{
	if (!Tree || !Tree->WidgetTree)
	{
		return;
	}
	Tree->WidgetTree->ForEachWidget([this](UWidget* Widget)
	{
		if (UButton* Button = Cast<UButton>(Widget))
		{
			USFUIButtonFx* Fx = NewObject<USFUIButtonFx>(this);
			Fx->Init(this, Button);
			Buttons.Add(Fx);
		}
	});
}

/** Fait avancer toutes les animations. */
void USFUIFeedback::Tick(float DeltaSeconds)
{
	for (USFUIButtonFx* Fx : Buttons)
	{
		Fx->Tick(DeltaSeconds);
	}
	const USFUIFeedbackStyle* Settings = GetStyle();
	for (int32 Index = Intros.Num() - 1; Index >= 0; --Index)
	{
		FIntro& Intro = Intros[Index];
		Intro.Time += DeltaSeconds;
		const float Alpha = FMath::Clamp(Intro.Time / FMath::Max(Settings->IntroDuration, 0.01f), 0.f, 1.f);
		if (UWidget* Widget = Intro.Widget.Get())
		{
			const float Eased = FMath::InterpEaseOut(0.f, 1.f, Alpha, 3.f);
			Widget->SetRenderOpacity(Eased);
			Widget->SetRenderTranslation(Intro.From * (1.f - Eased));
		}
		if (Alpha >= 1.f)
		{
			Intros.RemoveAt(Index);
		}
	}
	for (int32 Index = Pops.Num() - 1; Index >= 0; --Index)
	{
		FPop& Current = Pops[Index];
		Current.Time += DeltaSeconds;
		const float Alpha = FMath::Clamp(Current.Time / 0.22f, 0.f, 1.f);
		if (UWidget* Widget = Current.Widget.Get())
		{
			Widget->SetRenderScale(FVector2D(1.f + (Settings->PopScale - 1.f) * FMath::Sin(Alpha * PI)));
		}
		if (Alpha >= 1.f)
		{
			Pops.RemoveAt(Index);
		}
	}
}

/** Joue un son d'interface. */
void USFUIFeedback::Play(ESFUISound Cue)
{
	const USFUIFeedbackStyle* Settings = GetStyle();
	if (Cue == ESFUISound::Slider)
	{
		const double Now = FPlatformTime::Seconds();
		if (Now - LastSliderSound < Settings->SliderSoundInterval)
		{
			return;
		}
		LastSliderSound = Now;
	}
	USoundBase* Sound = nullptr;
	switch (Cue)
	{
	case ESFUISound::Hover: Sound = Settings->HoverSound; break;
	case ESFUISound::Click: Sound = Settings->ClickSound; break;
	case ESFUISound::Back: Sound = Settings->BackSound; break;
	case ESFUISound::Tab: Sound = Settings->TabSound; break;
	case ESFUISound::Slider: Sound = Settings->SliderSound; break;
	case ESFUISound::Capture: Sound = Settings->CaptureSound; break;
	case ESFUISound::Assign: Sound = Settings->AssignSound; break;
	case ESFUISound::Cancel: Sound = Settings->CancelSound; break;
	case ESFUISound::Open: Sound = Settings->OpenSound; break;
	}
	if (Sound)
	{
		// Le son survit au changement de niveau (bouton « Nouvelle partie »).
		if (UAudioComponent* Audio = UGameplayStatics::SpawnSound2D(GetOuter(), Sound, Settings->Volume, 1.f, 0.f, nullptr, true))
		{
			Audio->bIsUISound = true;
		}
	}
}

/** Fait apparaître des widgets l'un après l'autre. */
void USFUIFeedback::PlayIntro(const TArray<UWidget*>& Widgets, const FVector2D& From)
{
	const bool bReduced = AreEffectsReduced();
	float Delay = 0.f;
	for (UWidget* Widget : Widgets)
	{
		if (!Widget)
		{
			continue;
		}
		Intros.RemoveAll([Widget](const FIntro& Intro) { return Intro.Widget.Get() == Widget; });
		Widget->SetRenderOpacity(0.f);
		Widget->SetRenderTranslation(bReduced ? FVector2D::ZeroVector : From);
		Intros.Add({ Widget, bReduced ? FVector2D::ZeroVector : From, -Delay });
		Delay += GetStyle()->IntroStagger;
	}
}

/** Petit rebond d'un élément dont la valeur vient de changer. */
void USFUIFeedback::Pop(UWidget* Widget)
{
	if (Widget && !AreEffectsReduced())
	{
		Pops.RemoveAll([Widget](const FPop& Current) { return Current.Widget.Get() == Widget; });
		Pops.Add({ Widget, 0.f });
	}
}

/** Éclat de couleur sur un bouton. */
void USFUIFeedback::Flash(const UButton* Button)
{
	for (USFUIButtonFx* Fx : Buttons)
	{
		if (Fx->GetButton() == Button)
		{
			Fx->Flash();
		}
	}
}

/** Fait pulser ce bouton. */
void USFUIFeedback::SetPulse(const UButton* Button)
{
	for (USFUIButtonFx* Fx : Buttons)
	{
		Fx->SetPulsing(Button && Fx->GetButton() == Button);
	}
}

/** Réglages utilisés. */
const USFUIFeedbackStyle* USFUIFeedback::GetStyle() const
{
	return Style ? Style.Get() : GetDefault<USFUIFeedbackStyle>();
}

/** Vrai si le joueur a réduit les effets visuels. */
bool USFUIFeedback::AreEffectsReduced() const
{
	const USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(GetOuter());
	return Settings && Settings->GetReduceEffects();
}
