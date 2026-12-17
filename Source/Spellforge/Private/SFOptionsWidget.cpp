#include "SFOptionsWidget.h"
#include "SFSettingsSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateTypes.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Font.h"

#define LOCTEXT_NAMESPACE "SFOptions"

namespace SFOptionsStyle
{
	const FLinearColor Gold(0.9f, 0.66f, 0.22f, 1.f);
	const FLinearColor Parchment(0.97f, 0.9f, 0.7f, 1.f);
	const FLinearColor ButtonFill(0.2f, 0.1f, 0.07f, 1.f);
	const FLinearColor ManaBlue(0.25f, 0.65f, 0.95f, 1.f);
	const FLinearColor PanelFill(0.03f, 0.02f, 0.015f, 1.f);
	const FLinearColor Dim(0.008f, 0.015f, 0.03f, 0.97f);
	const FLinearColor OutlineDark(0.18f, 0.07f, 0.05f, 1.f);

	/** Police MedievalSharp du projet (police par défaut si elle est introuvable). */
	static FSlateFontInfo MakeFont(int32 Size)
	{
		const UFont* Font = LoadObject<UFont>(nullptr, TEXT("/Game/Asset/Font/MedievalSharp-Regular_Font.MedievalSharp-Regular_Font"));
		if (Font)
		{
			return FSlateFontInfo(Font, Size);
		}
		return FCoreStyle::GetDefaultFontStyle("Bold", Size);
	}

	/** Style de bouton : fond brun et contour or, bleu cristal au survol, or lorsqu'il est enfoncé. */
	static FButtonStyle MakeButtonStyle()
	{
		FButtonStyle Style;
		Style.SetNormal(FSlateRoundedBoxBrush(ButtonFill, 2.f, Gold, 3.f));
		Style.SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.04f, 0.13f, 0.3f, 1.f), 2.f, ManaBlue, 3.f));
		Style.SetPressed(FSlateRoundedBoxBrush(Gold, 2.f, Parchment, 3.f));
		Style.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(0.08f, 0.06f, 0.05f, 1.f), 2.f, FLinearColor(0.3f, 0.25f, 0.15f, 1.f), 2.f));
		Style.SetNormalPadding(FMargin(28.f, 10.f));
		Style.SetPressedPadding(FMargin(28.f, 12.f, 28.f, 8.f));
		return Style;
	}

	/** Liste déroulante : police du projet, texte parchemin, bouton dans la charte. */
	static void StyleCombo(UComboBoxString* Box)
	{
		Box->Font = MakeFont(22);
		Box->ForegroundColor = FSlateColor(Parchment);
		Box->WidgetStyle.ComboButtonStyle.ButtonStyle = MakeButtonStyle();
	}

	/** Case à cocher : images teintées en or. */
	static void StyleCheckBox(UCheckBox* Box)
	{
		FCheckBoxStyle& Style = Box->WidgetStyle;
		for (FSlateBrush* Brush : { &Style.UncheckedImage, &Style.UncheckedHoveredImage, &Style.UncheckedPressedImage,
			&Style.CheckedImage, &Style.CheckedHoveredImage, &Style.CheckedPressedImage,
			&Style.UndeterminedImage, &Style.UndeterminedHoveredImage, &Style.UndeterminedPressedImage })
		{
			Brush->TintColor = FSlateColor(Gold);
		}
	}
}

/** Ouvre l'écran Options par-dessus le menu courant. */
USFOptionsWidget* USFOptionsWidget::Open(APlayerController* Owner, TSubclassOf<USFOptionsWidget> WidgetClass)
{
	if (!Owner)
	{
		return nullptr;
	}
	if (!WidgetClass)
	{
		WidgetClass = USFOptionsWidget::StaticClass();
	}
	USFOptionsWidget* Widget = CreateWidget<USFOptionsWidget>(Owner, WidgetClass);
	if (Widget)
	{
		Widget->AddToViewport(50);
	}
	return Widget;
}

/** Event : construit la mise en page si le Widget Blueprint n'en a pas. */
void USFOptionsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (!WidgetTree)
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
	}
	if (!WidgetTree->RootWidget)
	{
		BuildLayout();
	}
}

/** Event : affiche les réglages actuels. */
void USFOptionsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	RefreshControls();
}

/** Event : enregistre les réglages à la fermeture. */
void USFOptionsWidget::NativeDestruct()
{
	if (const USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this))
	{
		Settings->SaveSettings();
	}
	Super::NativeDestruct();
}

/** Crée un texte avec la taille indiquée. */
UTextBlock* USFOptionsWidget::MakeText(const FText& Text, int32 Size)
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Block->SetText(Text);
	Block->SetFont(SFOptionsStyle::MakeFont(Size));
	Block->SetColorAndOpacity(FSlateColor(SFOptionsStyle::Parchment));
	return Block;
}

/** Ajoute une ligne « libellé + contrôle » et renvoie la boîte du contrôle. */
UHorizontalBox* USFOptionsWidget::AddRow(UVerticalBox* List, const FText& Label)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UVerticalBoxSlot* RowSlot = List->AddChildToVerticalBox(Row);
	RowSlot->SetPadding(FMargin(0.f, 10.f));

	// Largeur du libellé portée de 280 à 420 px et marge à droite : « Réduction des effets visuels » débordait sur la case.
	USizeBox* LabelBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	LabelBox->SetWidthOverride(420.f);
	LabelBox->AddChild(MakeText(Label, 22));
	UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(LabelBox);
	LabelSlot->SetPadding(FMargin(0.f, 0.f, 20.f, 0.f));
	LabelSlot->SetVerticalAlignment(VAlign_Center);

	UHorizontalBox* Control = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UHorizontalBoxSlot* ControlSlot = Row->AddChildToHorizontalBox(Control);
	ControlSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	ControlSlot->SetVerticalAlignment(VAlign_Center);
	return Control;
}

/** Ajoute un curseur et son texte de valeur dans une ligne. */
USlider* USFOptionsWidget::AddSlider(UHorizontalBox* Row, float Min, float Max, float Step, TObjectPtr<UTextBlock>& ValueText)
{
	USlider* Slider = WidgetTree->ConstructWidget<USlider>(USlider::StaticClass());
	Slider->SetMinValue(Min);
	Slider->SetMaxValue(Max);
	Slider->SetStepSize(Step);
	Slider->SetSliderBarColor(FLinearColor(0.2f, 0.1f, 0.07f, 1.f));
	Slider->SetSliderHandleColor(SFOptionsStyle::Gold);
	UHorizontalBoxSlot* SliderSlot = Row->AddChildToHorizontalBox(Slider);
	SliderSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	SliderSlot->SetVerticalAlignment(VAlign_Center);

	ValueText = MakeText(FText::GetEmpty(), 20);
	ValueText->SetJustification(ETextJustify::Right);
	USizeBox* ValueBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ValueBox->SetWidthOverride(100.f);
	ValueBox->AddChild(ValueText);
	UHorizontalBoxSlot* ValueSlot = Row->AddChildToHorizontalBox(ValueBox);
	ValueSlot->SetPadding(FMargin(12.f, 0.f, 0.f, 0.f));
	ValueSlot->SetVerticalAlignment(VAlign_Center);
	return Slider;
}

/** Crée tous les éléments de l'écran. */
void USFOptionsWidget::BuildLayout()
{
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Background->SetBrushColor(SFOptionsStyle::Dim);
	Background->SetHorizontalAlignment(HAlign_Center);
	Background->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Background;

	// Panneau central : fond brun sombre, contour or.
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Panel->SetBrush(FSlateRoundedBoxBrush(SFOptionsStyle::PanelFill, 6.f, SFOptionsStyle::Gold, 4.f));
	Panel->SetPadding(FMargin(56.f, 40.f));
	Background->SetContent(Panel);

	USizeBox* Column = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Column->SetWidthOverride(980.f);
	Panel->SetContent(Column);

	UVerticalBox* List = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Column->AddChild(List);

	UTextBlock* Title = MakeText(LOCTEXT("Title", "Options"), 56);
	FSlateFontInfo TitleFont = SFOptionsStyle::MakeFont(56);
	TitleFont.OutlineSettings.OutlineSize = 3;
	TitleFont.OutlineSettings.OutlineColor = SFOptionsStyle::OutlineDark;
	Title->SetFont(TitleFont);
	Title->SetColorAndOpacity(FSlateColor(SFOptionsStyle::Gold));
	UVerticalBoxSlot* TitleSlot = List->AddChildToVerticalBox(Title);
	TitleSlot->SetHorizontalAlignment(HAlign_Center);
	TitleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 28.f));

	// Contrôles et caméra.
	SensitivitySlider = AddSlider(AddRow(List, LOCTEXT("Sensitivity", "Sensibilité de la souris")),
		USFSettingsSubsystem::MinSensitivity, USFSettingsSubsystem::MaxSensitivity, 0.05f, SensitivityText);
	SensitivitySlider->OnValueChanged.AddDynamic(this, &USFOptionsWidget::OnSensitivityChanged);
	FovSlider = AddSlider(AddRow(List, LOCTEXT("Fov", "Champ de vision (FOV)")),
		USFSettingsSubsystem::MinFieldOfView, USFSettingsSubsystem::MaxFieldOfView, 1.f, FovText);
	FovSlider->OnValueChanged.AddDynamic(this, &USFOptionsWidget::OnFovChanged);

	// Audio.
	MusicSlider = AddSlider(AddRow(List, LOCTEXT("Music", "Volume de la musique")), 0.f, 1.f, 0.01f, MusicText);
	MusicSlider->OnValueChanged.AddDynamic(this, &USFOptionsWidget::OnMusicChanged);
	SfxSlider = AddSlider(AddRow(List, LOCTEXT("Sfx", "Volume des effets sonores")), 0.f, 1.f, 0.01f, SfxText);
	SfxSlider->OnValueChanged.AddDynamic(this, &USFOptionsWidget::OnSfxChanged);

	// Langue.
	LanguageBox = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass());
	LanguageBox->AddOption(TEXT("Français"));
	LanguageBox->AddOption(TEXT("English"));
	SFOptionsStyle::StyleCombo(LanguageBox);
	LanguageBox->OnSelectionChanged.AddDynamic(this, &USFOptionsWidget::OnLanguageChanged);
	AddRow(List, LOCTEXT("Language", "Langue"))->AddChildToHorizontalBox(LanguageBox)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	// Graphismes.
	QualityBox = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass());
	QualityBox->AddOption(LOCTEXT("QualityLow", "Basse").ToString());
	QualityBox->AddOption(LOCTEXT("QualityMedium", "Moyenne").ToString());
	QualityBox->AddOption(LOCTEXT("QualityHigh", "Élevée").ToString());
	QualityBox->AddOption(LOCTEXT("QualityEpic", "Épique").ToString());
	SFOptionsStyle::StyleCombo(QualityBox);
	QualityBox->OnSelectionChanged.AddDynamic(this, &USFOptionsWidget::OnQualityChanged);
	AddRow(List, LOCTEXT("Quality", "Qualité graphique"))->AddChildToHorizontalBox(QualityBox)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	// Réduction des effets visuels.
	ReduceEffectsBox = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass());
	SFOptionsStyle::StyleCheckBox(ReduceEffectsBox);
	ReduceEffectsBox->OnCheckStateChanged.AddDynamic(this, &USFOptionsWidget::OnReduceEffectsChanged);
	UHorizontalBoxSlot* CheckSlot = AddRow(List, LOCTEXT("ReduceEffects", "Réduction des effets visuels"))->AddChildToHorizontalBox(ReduceEffectsBox);
	CheckSlot->SetPadding(FMargin(8.f, 0.f, 0.f, 0.f));
	CheckSlot->SetVerticalAlignment(VAlign_Center);

	// Boutons.
	UHorizontalBox* Buttons = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UVerticalBoxSlot* ButtonsSlot = List->AddChildToVerticalBox(Buttons);
	ButtonsSlot->SetHorizontalAlignment(HAlign_Center);
	ButtonsSlot->SetPadding(FMargin(0.f, 32.f, 0.f, 0.f));

	UButton* Reset = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Reset->SetStyle(SFOptionsStyle::MakeButtonStyle());
	Reset->SetBackgroundColor(FLinearColor::White);
	Reset->AddChild(MakeText(LOCTEXT("Reset", "Valeurs par défaut"), 24));
	Reset->OnClicked.AddDynamic(this, &USFOptionsWidget::OnResetClicked);
	Buttons->AddChildToHorizontalBox(Reset)->SetPadding(FMargin(12.f, 0.f));

	UButton* Back = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Back->SetStyle(SFOptionsStyle::MakeButtonStyle());
	Back->SetBackgroundColor(FLinearColor::White);
	Back->AddChild(MakeText(LOCTEXT("Back", "Retour"), 24));
	Back->OnClicked.AddDynamic(this, &USFOptionsWidget::OnBackClicked);
	Buttons->AddChildToHorizontalBox(Back)->SetPadding(FMargin(12.f, 0.f));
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
	if (SensitivitySlider)
	{
		SensitivitySlider->SetValue(Settings->GetMouseSensitivity());
	}
	if (FovSlider)
	{
		FovSlider->SetValue(Settings->GetFieldOfView());
	}
	if (MusicSlider)
	{
		MusicSlider->SetValue(Settings->GetMusicVolume());
	}
	if (SfxSlider)
	{
		SfxSlider->SetValue(Settings->GetSfxVolume());
	}
	if (LanguageBox)
	{
		LanguageBox->SetSelectedIndex(Settings->GetLanguage() == TEXT("en") ? 1 : 0);
	}
	if (QualityBox)
	{
		QualityBox->SetSelectedIndex(Settings->GetGraphicsQuality());
	}
	if (ReduceEffectsBox)
	{
		ReduceEffectsBox->SetIsChecked(Settings->GetReduceEffects());
	}
	bRefreshing = false;
	RefreshValueTexts();
}

/** Met à jour les textes de valeur des curseurs. */
void USFOptionsWidget::RefreshValueTexts()
{
	const USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this);
	if (!Settings)
	{
		return;
	}
	if (SensitivityText)
	{
		SensitivityText->SetText(FText::FromString(FString::Printf(TEXT("%.2f"), Settings->GetMouseSensitivity())));
	}
	if (FovText)
	{
		FovText->SetText(FText::AsNumber(FMath::RoundToInt(Settings->GetFieldOfView())));
	}
	if (MusicText)
	{
		MusicText->SetText(FText::FromString(FString::Printf(TEXT("%d %%"), FMath::RoundToInt(Settings->GetMusicVolume() * 100.f))));
	}
	if (SfxText)
	{
		SfxText->SetText(FText::FromString(FString::Printf(TEXT("%d %%"), FMath::RoundToInt(Settings->GetSfxVolume() * 100.f))));
	}
}

/** Event : sensibilité modifiée. */
void USFOptionsWidget::OnSensitivityChanged(float Value)
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this); Settings && !bRefreshing)
	{
		Settings->SetMouseSensitivity(Value);
		RefreshValueTexts();
	}
}

/** Event : champ de vision modifié. */
void USFOptionsWidget::OnFovChanged(float Value)
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this); Settings && !bRefreshing)
	{
		Settings->SetFieldOfView(Value);
		RefreshValueTexts();
	}
}

/** Event : volume de la musique modifié. */
void USFOptionsWidget::OnMusicChanged(float Value)
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this); Settings && !bRefreshing)
	{
		Settings->SetMusicVolume(Value);
		RefreshValueTexts();
	}
}

/** Event : volume des effets sonores modifié. */
void USFOptionsWidget::OnSfxChanged(float Value)
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this); Settings && !bRefreshing)
	{
		Settings->SetSfxVolume(Value);
		RefreshValueTexts();
	}
}

/** Event : langue choisie. */
void USFOptionsWidget::OnLanguageChanged(FString Item, ESelectInfo::Type SelectionType)
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this); Settings && !bRefreshing && LanguageBox)
	{
		Settings->SetLanguage(LanguageBox->GetSelectedIndex() == 1 ? TEXT("en") : TEXT("fr"));
	}
}

/** Event : qualité graphique choisie. */
void USFOptionsWidget::OnQualityChanged(FString Item, ESelectInfo::Type SelectionType)
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this); Settings && !bRefreshing && QualityBox)
	{
		Settings->SetGraphicsQuality(QualityBox->GetSelectedIndex());
	}
}

/** Event : case « réduction des effets » cochée ou décochée. */
void USFOptionsWidget::OnReduceEffectsChanged(bool bChecked)
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this); Settings && !bRefreshing)
	{
		Settings->SetReduceEffects(bChecked);
	}
}

/** Event : bouton « Valeurs par défaut ». */
void USFOptionsWidget::OnResetClicked()
{
	if (USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this))
	{
		Settings->ResetToDefaults();
		RefreshControls();
	}
}

/** Event : bouton « Retour ». */
void USFOptionsWidget::OnBackClicked()
{
	RemoveFromParent();
}

#undef LOCTEXT_NAMESPACE
