// SpellForge - écran d'options (sf-08).

#include "UI/SFOptionsWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CheckBox.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "UI/SFGameUserSettings.h"
#include "UI/SFOptionsSettings.h"
#include "UI/SFUIText.h"

namespace
{
	/** Codes de langue, dans l'ordre de bascule. */
	const TCHAR* LanguageCodes[] = { TEXT("fr"), TEXT("en") };

	/** Noms des langues, écrits dans leur propre langue (non traduits). */
	const TCHAR* LanguageNames[] = { TEXT("Français"), TEXT("English") };

	/** Clés des niveaux de qualité, de 0 (basse) à 3 (épique). */
	const TCHAR* QualityKeys[] = { TEXT("Quality.Low"), TEXT("Quality.Medium"), TEXT("Quality.High"), TEXT("Quality.Epic") };

	/**
	 * Écrit un texte localisé si le libellé existe.
	 * @param Label  Libellé (peut être nul).
	 * @param Key    Clé du texte.
	 */
	void SetText(UTextBlock* Label, const TCHAR* Key)
	{
		if (Label)
		{
			Label->SetText(SFUIText::Get(Key));
		}
	}
}

bool USFOptionsWidget::Initialize()
{
	const bool bResult = Super::Initialize();
	if (bResult && !IsTemplate() && (!WidgetTree || !WidgetTree->RootWidget))
	{
		// Classe C++ utilisée sans Blueprint : l'arbre peut ne pas exister.
		if (!WidgetTree)
		{
			WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
		}
		BuildDefaultLayout();
	}
	return bResult;
}

void USFOptionsWidget::Close()
{
	if (USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings())
	{
		Settings->SaveSettings();
	}
	OnClosed.Broadcast();
	RemoveFromParent();
}

void USFOptionsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	LoadFromSettings();

	if (SensitivitySlider)
	{
		SensitivitySlider->OnValueChanged.AddUniqueDynamic(this, &USFOptionsWidget::HandleSensitivityChanged);
	}
	if (FovSlider)
	{
		FovSlider->OnValueChanged.AddUniqueDynamic(this, &USFOptionsWidget::HandleFovChanged);
	}
	if (MusicSlider)
	{
		MusicSlider->OnValueChanged.AddUniqueDynamic(this, &USFOptionsWidget::HandleMusicChanged);
	}
	if (SfxSlider)
	{
		SfxSlider->OnValueChanged.AddUniqueDynamic(this, &USFOptionsWidget::HandleSfxChanged);
	}
	if (LanguageButton)
	{
		LanguageButton->OnClicked.AddUniqueDynamic(this, &USFOptionsWidget::HandleLanguageClicked);
	}
	if (QualityButton)
	{
		QualityButton->OnClicked.AddUniqueDynamic(this, &USFOptionsWidget::HandleQualityClicked);
	}
	if (ReducedEffectsCheck)
	{
		ReducedEffectsCheck->OnCheckStateChanged.AddUniqueDynamic(this, &USFOptionsWidget::HandleReducedEffectsChanged);
	}
	if (BackButton)
	{
		BackButton->OnClicked.AddUniqueDynamic(this, &USFOptionsWidget::HandleBackClicked);
	}
}

void USFOptionsWidget::BuildDefaultLayout()
{
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Root;

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.02f, 0.92f));
	Panel->SetPadding(FMargin(40.f));
	UCanvasPanelSlot* PanelSlot = Root->AddChildToCanvas(Panel);
	PanelSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	PanelSlot->SetAlignment(FVector2D(0.5, 0.5));
	PanelSlot->SetAutoSize(true);

	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
	Panel->SetContent(Box);

	TitleLabel = WidgetTree->ConstructWidget<UTextBlock>();
	Box->AddChildToVerticalBox(TitleLabel)->SetHorizontalAlignment(HAlign_Center);

	SensitivitySlider = WidgetTree->ConstructWidget<USlider>();
	AddRow(Box, SensitivityLabel, SensitivitySlider, &SensitivityValue);
	FovSlider = WidgetTree->ConstructWidget<USlider>();
	AddRow(Box, FovLabel, FovSlider, &FovValue);
	MusicSlider = WidgetTree->ConstructWidget<USlider>();
	AddRow(Box, MusicLabel, MusicSlider);
	SfxSlider = WidgetTree->ConstructWidget<USlider>();
	AddRow(Box, SfxLabel, SfxSlider);
	auto MakeCycleButton = [this](TObjectPtr<UTextBlock>& Text)
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>();
		Text = WidgetTree->ConstructWidget<UTextBlock>();
		Text->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
		Button->AddChild(Text);
		return Button;
	};
	LanguageButton = MakeCycleButton(LanguageValue);
	AddRow(Box, LanguageLabel, LanguageButton);
	QualityButton = MakeCycleButton(QualityValue);
	AddRow(Box, QualityLabel, QualityButton);
	ReducedEffectsCheck = WidgetTree->ConstructWidget<UCheckBox>();
	AddRow(Box, ReducedEffectsLabel, ReducedEffectsCheck);

	BackButton = WidgetTree->ConstructWidget<UButton>();
	BackLabel = WidgetTree->ConstructWidget<UTextBlock>();
	BackLabel->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
	BackButton->AddChild(BackLabel);
	UVerticalBoxSlot* BackSlot = Box->AddChildToVerticalBox(BackButton);
	BackSlot->SetHorizontalAlignment(HAlign_Center);
	BackSlot->SetPadding(FMargin(0.f, 24.f, 0.f, 0.f));
}

void USFOptionsWidget::AddRow(UVerticalBox* Box, TObjectPtr<UTextBlock>& Label, UWidget* Control, TObjectPtr<UTextBlock>* Value)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	Box->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.f, 10.f, 0.f, 0.f));

	auto AddSized = [this, Row](UWidget* Child, float Width)
	{
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
		Size->SetWidthOverride(Width);
		Size->AddChild(Child);
		Row->AddChildToHorizontalBox(Size)->SetVerticalAlignment(VAlign_Center);
	};

	Label = WidgetTree->ConstructWidget<UTextBlock>();
	AddSized(Label, 340.f);
	AddSized(Control, 280.f);

	UTextBlock* ValueText = WidgetTree->ConstructWidget<UTextBlock>();
	ValueText->SetJustification(ETextJustify::Right);
	AddSized(ValueText, 70.f);
	if (Value)
	{
		*Value = ValueText;
	}
}

void USFOptionsWidget::LoadFromSettings()
{
	TGuardValue<bool> Guard(bLoading, true);
	RefreshTexts();

	const USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings();
	if (!Settings)
	{
		return;
	}
	const USFOptionsSettings* Options = GetDefault<USFOptionsSettings>();
	if (SensitivitySlider)
	{
		SensitivitySlider->SetValue(FMath::GetRangePct(Options->MinMouseSensitivity,
			Options->MaxMouseSensitivity, Settings->GetMouseSensitivity()));
	}
	if (FovSlider)
	{
		FovSlider->SetValue(FMath::GetRangePct(Options->MinFieldOfView,
			Options->MaxFieldOfView, Settings->GetFieldOfView()));
	}
	if (MusicSlider)
	{
		MusicSlider->SetValue(Settings->GetMusicVolume());
	}
	if (SfxSlider)
	{
		SfxSlider->SetValue(Settings->GetSfxVolume());
	}
	if (ReducedEffectsCheck)
	{
		ReducedEffectsCheck->SetIsChecked(Settings->AreEffectsReduced());
	}
	RefreshValues();
}

void USFOptionsWidget::RefreshTexts()
{
	SetText(TitleLabel, TEXT("Options.Title"));
	SetText(SensitivityLabel, TEXT("Options.Sensitivity"));
	SetText(FovLabel, TEXT("Options.FOV"));
	SetText(MusicLabel, TEXT("Options.Music"));
	SetText(SfxLabel, TEXT("Options.Sfx"));
	SetText(LanguageLabel, TEXT("Options.Language"));
	SetText(QualityLabel, TEXT("Options.Quality"));
	SetText(ReducedEffectsLabel, TEXT("Options.ReducedEffects"));
	SetText(BackLabel, TEXT("Options.Back"));

}

void USFOptionsWidget::RefreshValues()
{
	const USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings();
	if (!Settings)
	{
		return;
	}
	if (SensitivityValue)
	{
		FNumberFormattingOptions Format;
		Format.MaximumFractionalDigits = 1;
		Format.MinimumFractionalDigits = 1;
		SensitivityValue->SetText(FText::AsNumber(Settings->GetMouseSensitivity(), &Format));
	}
	if (FovValue)
	{
		FovValue->SetText(FText::AsNumber(FMath::RoundToInt(Settings->GetFieldOfView())));
	}
	if (LanguageValue)
	{
		LanguageValue->SetText(FText::FromString(LanguageNames[Settings->GetLanguage() == LanguageCodes[1] ? 1 : 0]));
	}
	if (QualityValue)
	{
		const int32 Level = Settings->GetOverallScalabilityLevel();
		QualityValue->SetText(Level >= 0
			? SFUIText::Get(QualityKeys[FMath::Min(Level, static_cast<int32>(UE_ARRAY_COUNT(QualityKeys)) - 1)])
			: FText::GetEmpty());
	}
}

void USFOptionsWidget::Commit()
{
	if (USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings())
	{
		Settings->NotifyChanged(this);
		RefreshValues();
	}
}

void USFOptionsWidget::HandleSensitivityChanged(float Value)
{
	USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings();
	if (Settings && !bLoading)
	{
		const USFOptionsSettings* Options = GetDefault<USFOptionsSettings>();
		Settings->SetMouseSensitivity(FMath::Lerp(Options->MinMouseSensitivity, Options->MaxMouseSensitivity, Value));
		Commit();
	}
}

void USFOptionsWidget::HandleFovChanged(float Value)
{
	USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings();
	if (Settings && !bLoading)
	{
		const USFOptionsSettings* Options = GetDefault<USFOptionsSettings>();
		Settings->SetFieldOfView(FMath::Lerp(Options->MinFieldOfView, Options->MaxFieldOfView, Value));
		Commit();
	}
}

void USFOptionsWidget::HandleMusicChanged(float Value)
{
	USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings();
	if (Settings && !bLoading)
	{
		Settings->SetMusicVolume(Value);
		Commit();
	}
}

void USFOptionsWidget::HandleSfxChanged(float Value)
{
	USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings();
	if (Settings && !bLoading)
	{
		Settings->SetSfxVolume(Value);
		Commit();
	}
}

void USFOptionsWidget::HandleLanguageClicked()
{
	if (USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings())
	{
		Settings->SetLanguage(LanguageCodes[Settings->GetLanguage() == LanguageCodes[0] ? 1 : 0]);
		Commit();
		RefreshTexts();
	}
}

void USFOptionsWidget::HandleQualityClicked()
{
	if (USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings())
	{
		const int32 Count = UE_ARRAY_COUNT(QualityKeys);
		Settings->SetOverallScalabilityLevel((Settings->GetOverallScalabilityLevel() + 1) % Count);
		Settings->ApplyNonResolutionSettings();
		Commit();
	}
}

void USFOptionsWidget::HandleReducedEffectsChanged(bool bChecked)
{
	USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings();
	if (Settings && !bLoading)
	{
		Settings->SetReducedEffects(bChecked);
		Commit();
	}
}

void USFOptionsWidget::HandleBackClicked()
{
	Close();
}
