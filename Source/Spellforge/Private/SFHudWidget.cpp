#include "SFHudWidget.h"
#include "SFSettingsSubsystem.h"
#include "SFBuildBase.h"
#include "SFCharacter.h"
#include "SFDynamite.h"
#include "SFElevatorLever.h"
#include "SFElevator.h"
#include "SFGameInstance.h"
#include "SFPickaxe.h"
#include "SFPortal.h"
#include "SFBasket.h"
#include "SFSpatialBag.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"

/** Event : retrouve l'ascenseur et écoute ses combos. */
void USFHudWidget::NativeConstruct()
{
	Super::NativeConstruct();
	Elevator = Cast<ASFElevator>(UGameplayStatics::GetActorOfClass(this, ASFElevator::StaticClass()));
	if (Elevator)
	{
		Elevator->OnComboChanged.AddUniqueDynamic(this, &USFHudWidget::OnComboChanged);
		Elevator->OnComboStarted.AddUniqueDynamic(this, &USFHudWidget::OnComboStarted);
		Elevator->OnComboFinished.AddUniqueDynamic(this, &USFHudWidget::OnComboFinished);
	}
}

/** Event : met à jour l'aide des touches, l'argent et le minuteur. */
void USFHudWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	UpdateKeyHints();
	UpdateMoney();
	UpdateElevatorTimer();
}

/** Affiche l'argent disponible. */
void USFHudWidget::UpdateMoney()
{
	const USFGameInstance* Game = Cast<USFGameInstance>(GetGameInstance());
	if (UTextBlock* Text = Cast<UTextBlock>(GetWidgetFromName(TEXT("Count-Money_T"))); Text && Game)
	{
		Text->SetText(FText::Format(NSLOCTEXT("SpellForge", "Money", "{0} $"), FText::AsNumber(Game->Money)));
	}
}

/** Avance la jauge de temps de l'ascenseur. */
void USFHudWidget::UpdateElevatorTimer()
{
	USlider* Slider = Cast<USlider>(GetWidgetFromName(TEXT("ComboTimeRemaining")));
	if (Slider && Elevator && Elevator->TimerComboMaxWithMineral > 0.f)
	{
		Slider->SetValue(Elevator->GetComboTimeRemaining() / Elevator->TimerComboMaxWithMineral);
	}
}

/** Affiche les touches utiles selon ce que le joueur tient ou regarde. */
void USFHudWidget::UpdateKeyHints()
{
	const ASFCharacter* Player = Cast<ASFCharacter>(GetOwningPlayerPawn());
	UTextBlock* Text = Cast<UTextBlock>(GetWidgetFromName(TEXT("KeyHintText")));
	UWidget* Bar = GetWidgetFromName(TEXT("KeyHintBar"));
	if (!Player || !Text || !Bar)
	{
		return;
	}
	if (Player->bPrecisionMode)
	{
		const FText Precision = NSLOCTEXT("SpellForge", "PrecisionHints",
			"[RMB] Select building    [R] Rotate    [LMB] Place    [A] Clear selection    [B] Exit precision");
		const USFSettingsSubsystem* Keys = USFSettingsSubsystem::Get(this);
		Text->SetText(Keys ? FText::FromString(Keys->FormatKeyHints(Precision.ToString())) : Precision);
		Bar->SetVisibility(ESlateVisibility::HitTestInvisible);
		return;
	}

	const UObject* Shown = Player->IsEquipped() ? Player->EquipActor.Get()
		: (Player->IsGrabbing() ? Player->GrabbedActor.Get() : static_cast<AActor*>(Player->CurrentLook.Get()));
	const ASFItemBase* Item = Cast<ASFItemBase>(Shown);
	if (!Item)
	{
		Bar->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	FString Hint;
	if (Player->IsEquipped())
	{
		Hint = Item->IsA<ASFSpatialBag>() ? TEXT("[LMB] Release item    [RMB] Store item")
			: Item->IsA<ASFBasket>() ? TEXT("[LMB] Shrink magic on/off    [RMB] Put in bucket")
			: (Item->IsA<ASFPickaxe>() ? TEXT("[LMB] Mine")
				: (Item->IsA<ASFDynamite>() ? TEXT("[RMB] Light fuse") : TEXT("[LMB] Use")));
		Hint += TEXT("    [A] Drop    [Hold A] Throw");
	}
	else if (Player->IsGrabbing())
	{
		Hint = TEXT("[RMB] Hold to rotate    [Wheel] Distance    ");
		Hint += Item->bIsTouchingGround ? TEXT("[LMB] Freeze    ") : TEXT("");
		Hint += Item->bEquippable ? TEXT("[E] Equip    ") : TEXT("");
		Hint += TEXT("[A] Drop    [Hold A] Throw");
	}
	else
	{
		Hint = Item->bEquippable ? TEXT("[RMB] Grab    [LMB] Freeze / Unfreeze    [E] Equip")
			: TEXT("[RMB] Grab    [LMB] Freeze / Unfreeze");
		Hint = Item->bGrabable ? TEXT("[RMB] Grab    ") : TEXT("");
		Hint += Item->bEquippable ? TEXT("[LMB] Freeze / Unfreeze    [E] Equip")
			: TEXT("[LMB] Freeze / Unfreeze");
	}
	if (Cast<ASFBuildBase>(Player->CurrentLook.Get()))
	{
		const ASFPortal* Portal = Cast<ASFPortal>(Player->CurrentLook.Get());
		const int32 DialPart = Portal ? ASFPortal::GetDialPart(Player->LookHit.GetComponent()) : -1;
		if (Portal && !Player->IsGrabbing() && !Player->IsEquipped())
		{
			Hint += DialPart < 0 ? TEXT("    [E] Known portals")
				: (DialPart < 4 ? TEXT("    [E] Turn mark")
					: (Portal->IsConnected() ? TEXT("    [E] Hang up") : TEXT("    [E] Call")));
		}
		Hint += (Portal && Portal->IsConnected()) ? TEXT("    [F] Hang up    [B] Precision build")
			: TEXT("    [F] On / Off    [B] Precision build");
	}
	if (Cast<ASFElevatorLever>(Player->CurrentLook.Get()))
	{
		Hint = TEXT("[F] Call Elevator");
	}
	const USFSettingsSubsystem* Keys = USFSettingsSubsystem::Get(this);
	Text->SetText(FText::FromString(Keys ? Keys->FormatKeyHints(Hint) : Hint));
	Bar->SetVisibility(ESlateVisibility::HitTestInvisible);
}

/** Event : le nombre de minerais du combo a changé. */
void USFHudWidget::OnComboChanged(int32 ComboCount)
{
	if (UTextBlock* Text = Cast<UTextBlock>(GetWidgetFromName(TEXT("ComboCount"))))
	{
		Text->SetText(FText::Format(NSLOCTEXT("SpellForge", "Combo", "x {0}"), FText::AsNumber(ComboCount)));
	}
}

/** Event : un combo commence. */
void USFHudWidget::OnComboStarted()
{
	SetComboVisible(ESlateVisibility::Visible);
}

/** Event : le combo est terminé. */
void USFHudWidget::OnComboFinished()
{
	SetComboVisible(ESlateVisibility::Hidden);
}

/** Affiche ou cache les éléments du combo. */
void USFHudWidget::SetComboVisible(ESlateVisibility NewVisibility)
{
	for (const TCHAR* Name : { TEXT("ComboCount"), TEXT("ComboTimeRemaining") })
	{
		if (UWidget* Widget = GetWidgetFromName(Name))
		{
			Widget->SetVisibility(NewVisibility);
		}
	}
}
