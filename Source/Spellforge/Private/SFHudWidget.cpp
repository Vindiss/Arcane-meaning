#include "SFHudWidget.h"
#include "SFBuildBase.h"
#include "SFCharacter.h"
#include "SFDynamite.h"
#include "SFSellCartLever.h"
#include "SFSellCart.h"
#include "SFElevatorButton.h"
#include "SFMineElevator.h"
#include "SFGameInstance.h"
#include "SFPickaxe.h"
#include "SFPortal.h"
#include "SFBasket.h"
#include "SFSpatialBag.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"

/** Event : cache les restes de l'ancien combo. */
void USFHudWidget::NativeConstruct()
{
	Super::NativeConstruct();
	HideObsoleteComboWidgets();
}

/** Event : met à jour l'aide des touches et l'argent. */
void USFHudWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	UpdateKeyHints();
	UpdateMoney();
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
		Text->SetText(NSLOCTEXT("SpellForge", "PrecisionHints",
			"[RMB] Select building    [R] Rotate    [LMB] Place    [A] Clear selection    [B] Exit precision"));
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
	if (const ASFSellCartLever* Lever = Cast<ASFSellCartLever>(Player->CurrentLook.Get()))
	{
		const ASFSellCart* SellCart = Lever->SellCart;
		const bool bHere = SellCart && SellCart->IsStoppedAt(Lever->GetActorLocation().Z + Lever->CallPositionOffset);
		Hint = !SellCart || SellCart->IsMoving() ? TEXT("Sell cart on its way")
			: (bHere ? (SellCart->HasItemsToSell() ? TEXT("[F] Send cart to sell") : TEXT("Sell cart is empty"))
				: TEXT("[F] Call sell cart"));
	}
	const ASFElevatorButton* Button = Cast<ASFElevatorButton>(Shown);
	if (Button && Button->IsInstalled())
	{
		const ASFMineElevator* Elevator = Button->GetElevator();
		Hint = Elevator->IsAt(Button->FloorNumber) ? FString::Printf(TEXT("Elevator is at floor %d"), Button->FloorNumber)
			: (Elevator->GetState() != ESFElevatorState::Idle ? FString(TEXT("Elevator on its way"))
				: (Button->IsCallButton() ? FString(TEXT("[F] Call elevator")) : FString::Printf(TEXT("[F] Go to floor %d"), Button->FloorNumber)));
	}
	else if (Button)
	{
		Hint = Player->IsGrabbing() ? TEXT("Bring it to its empty socket in the elevator    [A] Drop")
			: FString::Printf(TEXT("[RMB] Grab elevator button %d"), Button->FloorNumber);
	}
	Text->SetText(FText::FromString(Hint));
	Bar->SetVisibility(ESlateVisibility::HitTestInvisible);
}

/** Cache les anciens éléments du combo : le chariot de vente n'a plus de minuteur. */
void USFHudWidget::HideObsoleteComboWidgets()
{
	for (const TCHAR* Name : { TEXT("ComboCount"), TEXT("ComboTimeRemaining") })
	{
		if (UWidget* Widget = GetWidgetFromName(Name))
		{
			Widget->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}
