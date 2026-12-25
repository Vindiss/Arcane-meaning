#include "SFOptionsWidget.h"
#include "SFKeyRowWidget.h"
#include "SFSettingsSubsystem.h"
#include "SFUIFeedback.h"
#include "SFUIFeedbackStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Internationalization/TextLocalizationManager.h"
#include "Components/Button.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/WidgetSwitcher.h"
#include "GameFramework/PlayerController.h"

#define LOCTEXT_NAMESPACE "SFOptions"

/** Branche un bouton nommé sur une fonction de l'écran. */
#define SF_BIND_BUTTON(Name, Function) \
	if (UButton* Button = Cast<UButton>(GetWidgetFromName(TEXT(Name)))) \
	{ \
		Button->OnClicked.AddUniqueDynamic(this, &USFOptionsWidget::Function); \
	}

/** Règle les bornes d'un curseur nommé et branche son Event. */
#define SF_BIND_SLIDER(Name, Min, Max, Step, Function) \
	if (USlider* Slider = Cast<USlider>(GetWidgetFromName(TEXT(Name)))) \
	{ \
		Slider->SetMinValue(Min); \
		Slider->SetMaxValue(Max); \
		Slider->SetStepSize(Step); \
		Slider->OnValueChanged.AddUniqueDynamic(this, &USFOptionsWidget::Function); \
	}

/** Ouvre l'écran Options ; le menu appelant est masqué. */
USFOptionsWidget* USFOptionsWidget::Open(APlayerController* Owner, TSubclassOf<USFOptionsWidget> WidgetClass, UUserWidget* Caller)
{
	// Sans Widget Blueprint il n'y a pas de mise en page : on n'ouvre rien.
	if (!Owner || !WidgetClass)
	{
		return nullptr;
	}
	USFOptionsWidget* Widget = CreateWidget<USFOptionsWidget>(Owner, WidgetClass);
	if (Widget)
	{
		if (Caller)
		{
			Widget->HiddenCaller = Caller;
			Caller->SetVisibility(ESlateVisibility::Collapsed);
		}
		Widget->AddToViewport(50);
		Widget->SetKeyboardFocus();
	}
	return Widget;
}

/** Event : branche les contrôles et crée les lignes de touches. */
void USFOptionsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	SF_BIND_SLIDER("SensitivitySlider", USFSettingsSubsystem::MinSensitivity, USFSettingsSubsystem::MaxSensitivity, 0.05f, OnSensitivityChanged);
	SF_BIND_SLIDER("FovSlider", USFSettingsSubsystem::MinFieldOfView, USFSettingsSubsystem::MaxFieldOfView, 1.f, OnFovChanged);
	SF_BIND_SLIDER("MusicSlider", 0.f, 1.f, 0.01f, OnMusicChanged);
	SF_BIND_SLIDER("SfxSlider", 0.f, 1.f, 0.01f, OnSfxChanged);
	SF_BIND_BUTTON("LanguagePrevButton", OnLanguageClicked);
	SF_BIND_BUTTON("LanguageNextButton", OnLanguageClicked);
	SF_BIND_BUTTON("QualityPrevButton", OnQualityPrevious);
	SF_BIND_BUTTON("QualityNextButton", OnQualityNext);
	SF_BIND_BUTTON("ReduceButton", OnReduceClicked);
	SF_BIND_BUTTON("SettingsTabButton", OnSettingsTab);
	SF_BIND_BUTTON("KeysTabButton", OnKeysTab);
	SF_BIND_BUTTON("ResetButton", OnResetClicked);
	SF_BIND_BUTTON("BackButton", OnBackClicked);
	BuildKeyRows();
	Feedback = USFUIFeedback::Create(this, FeedbackStyle);
	for (const USFKeyRowWidget* Row : KeyRows)
	{
		Feedback->AddTree(Row);
	}
}

/** Crée une ligne par commande. */
void USFOptionsWidget::BuildKeyRows()
{
	UVerticalBox* Left = Cast<UVerticalBox>(GetWidgetFromName(TEXT("KeyColumnLeft")));
	UVerticalBox* Right = Cast<UVerticalBox>(GetWidgetFromName(TEXT("KeyColumnRight")));
	if (!Left || !Right || !KeyRowClass)
	{
		return;
	}
	for (const FSFKeyCommand& Command : USFSettingsSubsystem::GetKeyCommands())
	{
		USFKeyRowWidget* Row = CreateWidget<USFKeyRowWidget>(this, KeyRowClass);
		if (!Row)
		{
			continue;
		}
		Row->Setup(Command.Id, Command.Label, FText::GetEmpty());
		Row->OnClicked.BindUObject(this, &USFOptionsWidget::StartCapture);
		(Command.bMovement ? Left : Right)->AddChildToVerticalBox(Row);
		KeyRows.Add(Row);
	}
}

/** Event : affiche les réglages actuels. */
void USFOptionsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	PendingCommand = NAME_None;
	ShowPage(0);
	RefreshControls();
	RefreshKeyRows();
	if (Feedback)
	{
		Feedback->Play(ESFUISound::Open);
		Feedback->PlayIntro({ GetWidgetFromName(TEXT("PanelLine")), GetWidgetFromName(TEXT("PanelBorder")) }, FVector2D(220.f, 0.f));
		Feedback->PlayIntro({ GetWidgetFromName(TEXT("TitleText")) }, FVector2D(-80.f, 0.f));
	}
}

/** Event : enregistre et réaffiche le menu appelant. */
void USFOptionsWidget::NativeDestruct()
{
	FinishLanguageTransition();
	if (const USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this))
	{
		Settings->SaveSettings();
	}
	if (UUserWidget* Caller = HiddenCaller.Get())
	{
		Caller->SetVisibility(ESlateVisibility::Visible);
	}
	Super::NativeDestruct();
}

/** Event : fait tourner le cercle. */
void USFOptionsWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (Feedback)
	{
		Feedback->Tick(InDeltaTime);
	}
	TickLanguageTransition(InDeltaTime);
	if (UWidget* Circle = GetWidgetFromName(TEXT("CercleImage")))
	{
		Circle->SetRenderTransformAngle(FMath::Fmod(Circle->GetRenderTransformAngle() + CircleDegreesPerSecond * InDeltaTime, 360.f));
	}
}

/** Event : saisie au clavier. */
FReply USFOptionsWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (!PendingCommand.IsNone())
	{
		FinishCapture(InKeyEvent.GetKey());
		return FReply::Handled();
	}
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		if (Feedback)
		{
			Feedback->Play(ESFUISound::Back);
		}
		OnBackClicked();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

/** Event : saisie d'un bouton de souris. */
FReply USFOptionsWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!PendingCommand.IsNone())
	{
		FinishCapture(InMouseEvent.GetEffectingButton());
		return FReply::Handled();
	}
	return Super::NativeOnPreviewMouseButtonDown(InGeometry, InMouseEvent);
}

/** Attend une nouvelle touche. */
void USFOptionsWidget::StartCapture(FName Command)
{
	PendingCommand = Command;
	RefreshKeyRows();
	SetKeyboardFocus();
	for (const USFKeyRowWidget* Row : KeyRows)
	{
		if (Feedback && Row->GetCommand() == Command)
		{
			Feedback->SetPulse(Cast<UButton>(Row->GetWidgetFromName(TEXT("KeyButton"))));
		}
	}
}

/** Termine la saisie. */
void USFOptionsWidget::FinishCapture(const FKey& Key)
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this))
	{
		TArray<FKey> Before;
		for (const USFKeyRowWidget* Row : KeyRows)
		{
			Before.Add(Settings->GetKey(Row->GetCommand()));
		}
		// Échap ou touche refusée : SetKey ne change rien.
		Settings->SetKey(PendingCommand, Key);
		Settings->SaveSettings();
		if (Feedback)
		{
			Feedback->SetPulse(nullptr);
			Feedback->Play(USFSettingsSubsystem::CanBindKey(Key) ? ESFUISound::Assign : ESFUISound::Cancel);
			// Éclat sur chaque ligne modifiée (les deux en cas d'échange).
			for (int32 Index = 0; Index < KeyRows.Num() && USFSettingsSubsystem::CanBindKey(Key); ++Index)
			{
				const FName Command = KeyRows[Index]->GetCommand();
				if (Command == PendingCommand || Settings->GetKey(Command) != Before[Index])
				{
					Feedback->Flash(Cast<UButton>(KeyRows[Index]->GetWidgetFromName(TEXT("KeyButton"))));
				}
			}
		}
	}
	PendingCommand = NAME_None;
	RefreshKeyRows();
}

/** Met à jour le nom de chaque touche. */
void USFOptionsWidget::RefreshKeyRows()
{
	const USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this);
	if (!Settings)
	{
		return;
	}
	for (USFKeyRowWidget* Row : KeyRows)
	{
		Row->SetKeyName(Row->GetCommand() == PendingCommand ? PressKeyText
			: USFSettingsSubsystem::GetKeyLabel(Settings->GetKey(Row->GetCommand())));
	}
}

/** Rebond sur une valeur modifiée ; les curseurs ont aussi leur son (les boutons en ont déjà un). */
void USFOptionsWidget::PopValue(FName Name, bool bSlider)
{
	if (Feedback)
	{
		Feedback->Pop(GetWidgetFromName(Name));
		if (bSlider)
		{
			Feedback->Play(ESFUISound::Slider);
		}
	}
}

/** Écrit un texte dans le TextBlock nommé. */
void USFOptionsWidget::SetText(FName Name, const FText& Value)
{
	if (UTextBlock* Text = Cast<UTextBlock>(GetWidgetFromName(Name)))
	{
		Text->SetText(Value);
	}
}

/** Affiche un onglet. */
void USFOptionsWidget::ShowPage(int32 Index)
{
	PageIndex = Index;
	PendingCommand = NAME_None;
	if (UWidgetSwitcher* Switcher = Cast<UWidgetSwitcher>(GetWidgetFromName(TEXT("PageSwitcher"))))
	{
		Switcher->SetActiveWidgetIndex(Index);
		if (Feedback)
		{
			Feedback->SetPulse(nullptr);
			Feedback->PlayIntro({ Switcher->GetActiveWidget() }, FVector2D(40.f, 0.f));
		}
	}
	// L'onglet choisi est entièrement opaque, l'autre est atténué.
	if (UWidget* Tab = GetWidgetFromName(TEXT("SettingsTabButton")))
	{
		Tab->SetRenderOpacity(Index == 0 ? 1.f : 0.55f);
	}
	if (UWidget* Tab = GetWidgetFromName(TEXT("KeysTabButton")))
	{
		Tab->SetRenderOpacity(Index == 1 ? 1.f : 0.55f);
	}
	RefreshKeyRows();
}

/** Recopie les réglages dans les contrôles. */
void USFOptionsWidget::RefreshControls()
{
	const USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this);
	if (!Settings)
	{
		return;
	}
	bRefreshing = true;
	const TPair<const TCHAR*, float> Values[] = {
		{ TEXT("SensitivitySlider"), Settings->GetMouseSensitivity() }, { TEXT("FovSlider"), Settings->GetFieldOfView() },
		{ TEXT("MusicSlider"), Settings->GetMusicVolume() }, { TEXT("SfxSlider"), Settings->GetSfxVolume() } };
	for (const TPair<const TCHAR*, float>& Value : Values)
	{
		if (USlider* Slider = Cast<USlider>(GetWidgetFromName(Value.Key)))
		{
			Slider->SetValue(Value.Value);
		}
	}
	bRefreshing = false;
	RefreshValueTexts();
}

/** Met à jour les textes de valeur. */
void USFOptionsWidget::RefreshValueTexts()
{
	const USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this);
	if (!Settings)
	{
		return;
	}
	const FText Qualities[] = { LOCTEXT("QualityLow", "Basse"), LOCTEXT("QualityMedium", "Moyenne"),
		LOCTEXT("QualityHigh", "Élevée"), LOCTEXT("QualityEpic", "Épique") };
	SetText(TEXT("SensitivityText"), FText::FromString(FString::Printf(TEXT("%.2f"), Settings->GetMouseSensitivity())));
	SetText(TEXT("FovText"), FText::AsNumber(FMath::RoundToInt(Settings->GetFieldOfView())));
	SetText(TEXT("MusicText"), FText::FromString(FString::Printf(TEXT("%d %%"), FMath::RoundToInt(Settings->GetMusicVolume() * 100.f))));
	SetText(TEXT("SfxText"), FText::FromString(FString::Printf(TEXT("%d %%"), FMath::RoundToInt(Settings->GetSfxVolume() * 100.f))));
	SetText(TEXT("LanguageText"), FText::FromString(Settings->GetLanguage() == TEXT("en") ? TEXT("English") : TEXT("Français")));
	SetText(TEXT("QualityText"), Qualities[FMath::Clamp(Settings->GetGraphicsQuality(), 0, 3)]);
	SetText(TEXT("ReduceText"), Settings->GetReduceEffects() ? LOCTEXT("Yes", "OUI") : LOCTEXT("No", "NON"));
}

/** Event : sensibilité modifiée. */
void USFOptionsWidget::OnSensitivityChanged(float Value)
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this); Settings && !bRefreshing)
	{
		Settings->SetMouseSensitivity(Value);
		RefreshValueTexts();
		PopValue(TEXT("SensitivityText"), true);
	}
}

/** Event : champ de vision modifié. */
void USFOptionsWidget::OnFovChanged(float Value)
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this); Settings && !bRefreshing)
	{
		Settings->SetFieldOfView(Value);
		RefreshValueTexts();
		PopValue(TEXT("FovText"), true);
	}
}

/** Event : volume de la musique modifié. */
void USFOptionsWidget::OnMusicChanged(float Value)
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this); Settings && !bRefreshing)
	{
		Settings->SetMusicVolume(Value);
		RefreshValueTexts();
		PopValue(TEXT("MusicText"), true);
	}
}

/** Event : volume des effets modifié. */
void USFOptionsWidget::OnSfxChanged(float Value)
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this); Settings && !bRefreshing)
	{
		Settings->SetSfxVolume(Value);
		RefreshValueTexts();
		PopValue(TEXT("SfxText"), true);
	}
}

/** Event : change de langue. */
void USFOptionsWidget::OnLanguageClicked()
{
	// Un changement à la fois.
	if (RuneElapsed >= 0.f)
	{
		return;
	}
	const USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this);
	// « Réduire les effets visuels » change la langue sans animation.
	if (!Settings || Settings->GetReduceEffects() || RuneGlyphs.IsEmpty() || RuneTransitionDuration <= 0.f)
	{
		SwitchLanguage();
		return;
	}
	StartLanguageTransition();
}

/** Relève les textes affichés et lance leur transformation. */
void USFOptionsWidget::StartLanguageTransition()
{
	RuneTexts.Reset();
	const auto Collect = [this](const UUserWidget* Widget)
	{
		if (!Widget || !Widget->WidgetTree)
		{
			return;
		}
		Widget->WidgetTree->ForEachWidget([this](UWidget* Child)
		{
			UTextBlock* Block = Cast<UTextBlock>(Child);
			if (!Block)
			{
				return;
			}
			const FString Shown = Block->GetText().ToString();
			// Les nombres et les symboles restent lisibles.
			for (const TCHAR Character : Shown)
			{
				if (FChar::IsAlpha(Character))
				{
					RuneTexts.Add({ Block, Block->GetText(), Shown });
					break;
				}
			}
		});
	};
	Collect(this);
	for (const USFKeyRowWidget* Row : KeyRows)
	{
		Collect(Row);
	}
	RuneElapsed = 0.f;
	RuneSinceStep = RuneStepSeconds;
	bRunesShown = false;
	bLanguageSwitched = false;
}

/** Fait avancer la transformation. */
void USFOptionsWidget::TickLanguageTransition(float DeltaTime)
{
	if (RuneElapsed < 0.f)
	{
		return;
	}
	// Le temps est borné : le blocage du rechargement ne fait pas sauter l'animation.
	const float Step = FMath::Min(DeltaTime, 0.05f);
	RuneElapsed += Step;
	RuneSinceStep += Step;
	const float Half = RuneTransitionDuration * 0.5f;

	if (!bLanguageSwitched)
	{
		if (RuneElapsed < Half)
		{
			if (RuneSinceStep >= RuneStepSeconds)
			{
				DrawRunes(RuneElapsed / Half, true);
			}
		}
		else if (!bRunesShown)
		{
			// Une image entièrement en runes est affichée avant de recharger les textes.
			DrawRunes(1.f, true);
			bRunesShown = true;
		}
		else
		{
			// Les runes continuent de changer tant que la traduction n'est pas lue.
			RuneElapsed = Half;
			if (!bLanguageLoading)
			{
				if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this))
				{
					bLanguageLoading = true;
					const int32 Ticket = ++LanguageTicket;
					TWeakObjectPtr<USFOptionsWidget> WeakThis(this);
					Settings->SetLanguageAsync(Settings->GetLanguage() == TEXT("en") ? TEXT("fr") : TEXT("en"), [WeakThis, Ticket]()
					{
						USFOptionsWidget* Self = WeakThis.Get();
						if (Self && Self->bLanguageLoading && Self->LanguageTicket == Ticket)
						{
							Self->bLanguageLoading = false;
							Self->CompleteLanguageSwitch();
							Self->DrawRunes(0.f, false);
						}
					});
				}
			}
			if (RuneSinceStep >= RuneStepSeconds)
			{
				DrawRunes(1.f, true);
			}
		}
		return;
	}

	if (RuneElapsed >= RuneTransitionDuration)
	{
		FinishLanguageTransition();
	}
	else if (RuneSinceStep >= RuneStepSeconds)
	{
		DrawRunes((RuneElapsed - Half) / Half, false);
	}
}

/** Change la langue et actualise les textes fournis par le code. */
void USFOptionsWidget::SwitchLanguage()
{
	USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this);
	if (!Settings)
	{
		return;
	}
	Settings->SetLanguage(Settings->GetLanguage() == TEXT("en") ? TEXT("fr") : TEXT("en"));
	CompleteLanguageSwitch();
}

/** Affiche les textes de la nouvelle langue. */
void USFOptionsWidget::CompleteLanguageSwitch()
{
	// Les textes localisés sont remis en place : ils suivent la nouvelle langue.
	for (const FSFRuneText& Rune : RuneTexts)
	{
		if (UTextBlock* Block = Rune.Block.Get())
		{
			Block->SetText(Rune.Text);
		}
	}
	RefreshValueTexts();
	RefreshKeyRows();
	for (FSFRuneText& Rune : RuneTexts)
	{
		if (const UTextBlock* Block = Rune.Block.Get())
		{
			Rune.Previous = Rune.Shown;
			Rune.Text = Block->GetText();
			Rune.Shown = Rune.Text.ToString();
		}
	}
	bLanguageSwitched = true;
}

/** Remet les vrais textes et termine. */
void USFOptionsWidget::FinishLanguageTransition()
{
	if (RuneElapsed < 0.f)
	{
		return;
	}
	if (bLanguageLoading)
	{
		// Fermeture pendant la lecture : on attend la fin puis on termine ici.
		bLanguageLoading = false;
		++LanguageTicket;
		FTextLocalizationManager::Get().WaitForAsyncTasks();
		CompleteLanguageSwitch();
	}
	else if (!bLanguageSwitched)
	{
		SwitchLanguage();
	}
	for (const FSFRuneText& Rune : RuneTexts)
	{
		if (UTextBlock* Block = Rune.Block.Get())
		{
			Block->SetText(Rune.Text);
		}
	}
	RuneTexts.Reset();
	RuneElapsed = -1.f;
	// Valeurs et touches ont pu changer pendant l'animation.
	RefreshValueTexts();
	RefreshKeyRows();
	PopValue(TEXT("LanguageText"), false);
}

/** Tire une rune au hasard. */
TCHAR USFOptionsWidget::RandomRune() const
{
	return RuneGlyphs[FMath::RandRange(0, RuneGlyphs.Len() - 1)];
}

/** Affiche les runes, de gauche à droite. */
void USFOptionsWidget::DrawRunes(float Progress, bool bToRunes)
{
	RuneSinceStep = 0.f;
	if (RuneGlyphs.IsEmpty())
	{
		return;
	}
	for (const FSFRuneText& Rune : RuneTexts)
	{
		UTextBlock* Block = Rune.Block.Get();
		if (!Block)
		{
			continue;
		}
		FString Result;
		if (bToRunes)
		{
			// Aller : les lettres deviennent des runes de gauche à droite.
			Result = Rune.Shown;
			for (int32 Index = 0; Index < Result.Len(); ++Index)
			{
				const float Position = static_cast<float>(Index) / Result.Len();
				if (Progress >= Position * 0.8f && !FChar::IsWhitespace(Result[Index]))
				{
					Result[Index] = RandomRune();
				}
			}
		}
		else
		{
			// Retour : les lettres en trop ou manquantes partent ou arrivent une à une.
			const float Grow = FMath::Clamp(Progress / FMath::Max(RuneLengthPortion, 0.1f), 0.f, 1.f);
			const int32 Length = FMath::RoundToInt(FMath::Lerp(static_cast<float>(Rune.Previous.Len()), static_cast<float>(Rune.Shown.Len()), Grow));
			for (int32 Index = 0; Index < Length; ++Index)
			{
				const bool bHasTarget = Index < Rune.Shown.Len();
				if (bHasTarget && Progress >= 0.2f + 0.8f * Index / Rune.Shown.Len())
				{
					Result.AppendChar(Rune.Shown[Index]);
				}
				else if (Index < Rune.Previous.Len() && FChar::IsWhitespace(Rune.Previous[Index]))
				{
					Result.AppendChar(Rune.Previous[Index]);
				}
				else
				{
					Result.AppendChar(RandomRune());
				}
			}
		}
		Block->SetText(FText::FromString(Result));
	}
}

/** Event : qualité précédente. */
void USFOptionsWidget::OnQualityPrevious()
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this))
	{
		Settings->SetGraphicsQuality((Settings->GetGraphicsQuality() + 3) % 4);
		RefreshValueTexts();
		PopValue(TEXT("QualityText"), false);
	}
}

/** Event : qualité suivante. */
void USFOptionsWidget::OnQualityNext()
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this))
	{
		Settings->SetGraphicsQuality((Settings->GetGraphicsQuality() + 1) % 4);
		RefreshValueTexts();
		PopValue(TEXT("QualityText"), false);
	}
}

/** Event : réduction des effets basculée. */
void USFOptionsWidget::OnReduceClicked()
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this))
	{
		Settings->SetReduceEffects(!Settings->GetReduceEffects());
		RefreshValueTexts();
		PopValue(TEXT("ReduceText"), false);
	}
}

/** Event : onglet Réglages. */
void USFOptionsWidget::OnSettingsTab()
{
	ShowPage(0);
}

/** Event : onglet Touches. */
void USFOptionsWidget::OnKeysTab()
{
	ShowPage(1);
}

/** Event : valeurs par défaut de l'onglet affiché. */
void USFOptionsWidget::OnResetClicked()
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this))
	{
		if (PageIndex == 1)
		{
			Settings->ResetKeys();
			RefreshKeyRows();
			for (const USFKeyRowWidget* Row : KeyRows)
			{
				if (Feedback)
				{
					Feedback->Flash(Cast<UButton>(Row->GetWidgetFromName(TEXT("KeyButton"))));
				}
			}
		}
		else
		{
			Settings->ResetToDefaults();
			RefreshControls();
		}
	}
}

/** Event : bouton « Retour ». */
void USFOptionsWidget::OnBackClicked()
{
	RemoveFromParent();
}

#undef SF_BIND_BUTTON
#undef SF_BIND_SLIDER
#undef LOCTEXT_NAMESPACE
