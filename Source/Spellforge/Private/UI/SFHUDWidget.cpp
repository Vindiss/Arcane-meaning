// SpellForge - HUD (sf-08).

#include "UI/SFHUDWidget.h"

#include "Components/TextBlock.h"
#include "Core/SFEconomySubsystem.h"
#include "Core/SFEventsSubsystem.h"
#include "Engine/GameInstance.h"
#include "UI/SFGameUserSettings.h"
#include "UI/SFUIText.h"

void USFHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (USFEconomySubsystem* Economy = GameInstance->GetSubsystem<USFEconomySubsystem>())
		{
			Economy->OnMoneyChanged.AddUniqueDynamic(this, &USFHUDWidget::HandleMoneyChanged);
		}
		if (USFEventsSubsystem* Events = GameInstance->GetSubsystem<USFEventsSubsystem>())
		{
			Events->OnOreSold.AddUniqueDynamic(this, &USFHUDWidget::HandleOreSold);
			Events->OnElevatorStateChanged.AddUniqueDynamic(this, &USFHUDWidget::HandleElevatorStateChanged);
		}
	}
	if (USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings())
	{
		Settings->OnSettingsChanged.AddUniqueDynamic(this, &USFHUDWidget::HandleSettingsChanged);
	}

	if (GainText)
	{
		GainText->SetVisibility(ESlateVisibility::Collapsed);
	}
	RefreshMoney();
}

void USFHUDWidget::NativeDestruct()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (USFEconomySubsystem* Economy = GameInstance->GetSubsystem<USFEconomySubsystem>())
		{
			Economy->OnMoneyChanged.RemoveDynamic(this, &USFHUDWidget::HandleMoneyChanged);
		}
		if (USFEventsSubsystem* Events = GameInstance->GetSubsystem<USFEventsSubsystem>())
		{
			Events->OnOreSold.RemoveDynamic(this, &USFHUDWidget::HandleOreSold);
			Events->OnElevatorStateChanged.RemoveDynamic(this, &USFHUDWidget::HandleElevatorStateChanged);
		}
	}
	if (USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings())
	{
		Settings->OnSettingsChanged.RemoveDynamic(this, &USFHUDWidget::HandleSettingsChanged);
	}

	Super::NativeDestruct();
}

void USFHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (ShakeRemaining > 0.f)
	{
		ShakeRemaining = FMath::Max(ShakeRemaining - InDeltaTime, 0.f);
		if (UWidget* Target = GetShakeTarget())
		{
			// L'amplitude décroît jusqu'à zéro, ce qui replace le bloc à sa position d'origine.
			const float Amplitude = ShakeAmplitude * ShakeRemaining / ShakeDuration;
			Target->SetRenderTranslation(FVector2D(FMath::FRandRange(-Amplitude, Amplitude), FMath::FRandRange(-Amplitude, Amplitude)));
		}
	}

	if (GainRemaining > 0.f && GainText)
	{
		GainRemaining = FMath::Max(GainRemaining - InDeltaTime, 0.f);
		const float Alpha = GainRemaining / GainDuration;
		GainText->SetRenderOpacity(FMath::Min(Alpha * 2.f, 1.f));
		GainText->SetRenderTranslation(FVector2D(0.0, -GainRise * (1.f - Alpha)));
		if (GainRemaining <= 0.f)
		{
			GainText->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void USFHUDWidget::HandleMoneyChanged(int64 NewMoney, int64 Delta)
{
	RefreshMoney();
}

void USFHUDWidget::HandleOreSold(const FSFOreInstance& Ore, int64 Value)
{
	const bool bNewBatch = GainBatch.Add(Value, FPlatformTime::Seconds(), GainDuration);
	if (GainText)
	{
		GainText->SetText(SFUIText::FormatGain(GainBatch.Total));
		GainText->SetVisibility(ESlateVisibility::HitTestInvisible);
		GainText->SetRenderOpacity(1.f);
		GainRemaining = GainDuration;
	}

	const USFGameUserSettings* Settings = USFGameUserSettings::GetSFSettings();
	if (!Settings || !Settings->AreEffectsReduced())
	{
		ShakeRemaining = ShakeDuration;
		if (bNewBatch)
		{
			OnSaleFeedback(Value);
		}
	}
}

void USFHUDWidget::HandleElevatorStateChanged(ESFElevatorState NewState)
{
	if (NewState == ESFElevatorState::Selling)
	{
		GainBatch.Reset();
	}
}

void USFHUDWidget::HandleSettingsChanged(USFGameUserSettings* Settings)
{
	RefreshMoney();
}

void USFHUDWidget::RefreshMoney()
{
	const UGameInstance* GameInstance = GetGameInstance();
	const USFEconomySubsystem* Economy = GameInstance ? GameInstance->GetSubsystem<USFEconomySubsystem>() : nullptr;
	if (MoneyText && Economy)
	{
		MoneyText->SetText(SFUIText::FormatMoney(Economy->GetMoney()));
	}
}

UWidget* USFHUDWidget::GetShakeTarget() const
{
	return MoneyContainer ? MoneyContainer.Get() : static_cast<UWidget*>(MoneyText.Get());
}
