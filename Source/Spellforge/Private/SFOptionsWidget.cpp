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

#define LOCTEXT_NAMESPACE "SFOptions"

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
	Block->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", Size));
	Block->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	return Block;
}

/** Ajoute une ligne « libellé + contrôle » et renvoie la boîte du contrôle. */
UHorizontalBox* USFOptionsWidget::AddRow(UVerticalBox* List, const FText& Label)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UVerticalBoxSlot* RowSlot = List->AddChildToVerticalBox(Row);
	RowSlot->SetPadding(FMargin(0.f, 8.f));

	USizeBox* LabelBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	LabelBox->SetWidthOverride(280.f);
	LabelBox->AddChild(MakeText(Label, 20));
	UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(LabelBox);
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
	UHorizontalBoxSlot* SliderSlot = Row->AddChildToHorizontalBox(Slider);
	SliderSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	SliderSlot->SetVerticalAlignment(VAlign_Center);

	ValueText = MakeText(FText::GetEmpty(), 18);
	ValueText->SetJustification(ETextJustify::Right);
	USizeBox* ValueBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ValueBox->SetWidthOverride(70.f);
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
	Background->SetBrushColor(FLinearColor(0.04f, 0.04f, 0.07f, 0.94f));
	Background->SetHorizontalAlignment(HAlign_Center);
	Background->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Background;

	USizeBox* Column = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	Column->SetWidthOverride(760.f);
	Background->SetContent(Column);

	UVerticalBox* List = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Column->AddChild(List);

	UTextBlock* Title = MakeText(LOCTEXT("Title", "Options"), 44);
	UVerticalBoxSlot* TitleSlot = List->AddChildToVerticalBox(Title);
	TitleSlot->SetHorizontalAlignment(HAlign_Center);
	TitleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 24.f));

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
	LanguageBox->OnSelectionChanged.AddDynamic(this, &USFOptionsWidget::OnLanguageChanged);
	AddRow(List, LOCTEXT("Language", "Langue"))->AddChildToHorizontalBox(LanguageBox)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	// Graphismes.
	QualityBox = WidgetTree->ConstructWidget<UComboBoxString>(UComboBoxString::StaticClass());
	QualityBox->AddOption(LOCTEXT("QualityLow", "Basse").ToString());
	QualityBox->AddOption(LOCTEXT("QualityMedium", "Moyenne").ToString());
	QualityBox->AddOption(LOCTEXT("QualityHigh", "Élevée").ToString());
	QualityBox->AddOption(LOCTEXT("QualityEpic", "Épique").ToString());
	QualityBox->OnSelectionChanged.AddDynamic(this, &USFOptionsWidget::OnQualityChanged);
	AddRow(List, LOCTEXT("Quality", "Qualité graphique"))->AddChildToHorizontalBox(QualityBox)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	// Réduction des effets visuels.
	ReduceEffectsBox = WidgetTree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass());
	ReduceEffectsBox->OnCheckStateChanged.AddDynamic(this, &USFOptionsWidget::OnReduceEffectsChanged);
	AddRow(List, LOCTEXT("ReduceEffects", "Réduction des effets visuels"))->AddChildToHorizontalBox(ReduceEffectsBox);

	// Boutons.
	UHorizontalBox* Buttons = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UVerticalBoxSlot* ButtonsSlot = List->AddChildToVerticalBox(Buttons);
	ButtonsSlot->SetHorizontalAlignment(HAlign_Center);
	ButtonsSlot->SetPadding(FMargin(0.f, 28.f, 0.f, 0.f));
	const FLinearColor ButtonColor(0.39f, 0.41f, 0.47f, 1.f);

	UButton* Reset = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Reset->SetBackgroundColor(ButtonColor);
	Reset->AddChild(MakeText(LOCTEXT("Reset", "Valeurs par défaut"), 20));
	Reset->OnClicked.AddDynamic(this, &USFOptionsWidget::OnResetClicked);
	Buttons->AddChildToHorizontalBox(Reset)->SetPadding(FMargin(8.f, 0.f));

	UButton* Back = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	Back->SetBackgroundColor(ButtonColor);
	Back->AddChild(MakeText(LOCTEXT("Back", "Retour"), 20));
	Back->OnClicked.AddDynamic(this, &USFOptionsWidget::OnBackClicked);
	Buttons->AddChildToHorizontalBox(Back)->SetPadding(FMargin(8.f, 0.f));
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
