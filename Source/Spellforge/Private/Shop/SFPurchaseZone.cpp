// SpellForge - boutique (sf-05) : zone d'achat.

#include "Shop/SFPurchaseZone.h"
#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/SFEconomySubsystem.h"
#include "Core/SFProgressionSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Shop/SFShopItem.h"
#include "Shop/SFShopLibrary.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "SFPurchaseZone"

ASFPurchaseZone::ASFPurchaseZone()
{
	DeliveryPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("DeliveryPoint"));
	DeliveryPoint->SetupAttachment(Volume);
	DeliveryPoint->SetRelativeLocation(FVector(200.f, 0.f, 0.f));
}

void ASFPurchaseZone::SetSubsystems(USFEconomySubsystem* InEconomy, USFProgressionSubsystem* InProgression)
{
	Economy = InEconomy;
	Progression = InProgression;
}

void ASFPurchaseZone::BeginPlay()
{
	Super::BeginPlay();

	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (!Economy)
		{
			Economy = GameInstance->GetSubsystem<USFEconomySubsystem>();
		}
		if (!Progression)
		{
			Progression = GameInstance->GetSubsystem<USFProgressionSubsystem>();
		}
	}
	ResetLabel();
}

void ASFPurchaseZone::ProcessZone()
{
	TSet<TWeakObjectPtr<ASFShopItem>> Present;
	for (AActor* Actor : FindActorsInZone())
	{
		ASFShopItem* Item = Cast<ASFShopItem>(Actor);
		// Un article tenu n'est pas « posé » : il pourra être retenté une fois lâché.
		if (!Item || Item->IsHeld())
		{
			continue;
		}
		Present.Add(Item);
		if (!AttemptedItems.Contains(Item))
		{
			TryPurchase(Item);
		}
	}
	AttemptedItems = MoveTemp(Present);
}

ESFPurchaseResult ASFPurchaseZone::TryPurchase(ASFShopItem* Item)
{
	FSFShopItemRow Row;
	FName ItemId;
	const bool bValid = IsValid(Item) && Economy && Progression
		&& USFShopLibrary::GetShopRow(Item->GetRowHandle(), Row, ItemId)
		&& USFShopLibrary::GetOfferState(Row, ItemId, Progression) == ESFShopOfferState::Available;

	// La classe est chargée avant de débiter : on ne fait jamais payer un article qui ne peut pas être livré.
	UClass* DeliveredClass = bValid && !Row.ItemClass.IsNull() ? Row.ItemClass.LoadSynchronous() : nullptr;

	if (!bValid || (!Row.ItemClass.IsNull() && !DeliveredClass))
	{
		ShowMessage(LOCTEXT("Unavailable", "Article indisponible"), FColor::Red);
		OnPurchaseRefused(ESFPurchaseResult::Unavailable, 0, Economy ? Economy->GetMoney() : 0);
		return ESFPurchaseResult::Unavailable;
	}

	const int64 Price = Row.ComputePrice(Progression->GetPurchaseCount(ItemId));
	if (!Economy->TrySpend(Price))
	{
		ShowMessage(FText::Format(LOCTEXT("NoMoney", "Pas assez d'argent : {0} / {1}"),
			FText::AsNumber(Economy->GetMoney()), FText::AsNumber(Price)), FColor::Red);
		OnPurchaseRefused(ESFPurchaseResult::NotEnoughMoney, Price, Economy->GetMoney());
		return ESFPurchaseResult::NotEnoughMoney;
	}

	// L'article quitte le monde avant les diffusions : un écouteur ne peut pas le racheter.
	Item->Destroy();

	Progression->RegisterPurchase(ItemId);
	if (Row.GrantsUpgrade())
	{
		Progression->SetUpgradeLevel(Row.GrantedUpgradeTag, Row.GrantedUpgradeLevel);
	}

	AActor* Delivered = nullptr;
	if (DeliveredClass)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		const FTransform Transform(DeliveryPoint->GetComponentRotation(), DeliveryPoint->GetComponentLocation());
		Delivered = GetWorld()->SpawnActor<AActor>(DeliveredClass, Transform, Params);
	}

	ShowMessage(FText::Format(LOCTEXT("Bought", "Acheté : {0}"), Row.DisplayName), FColor::Green);
	OnPurchaseSucceeded(ItemId, Price, Delivered);
	return ESFPurchaseResult::Success;
}

void ASFPurchaseZone::ShowMessage(const FText& Message, const FColor& Color)
{
	Label->SetText(Message);
	Label->SetTextRenderColor(Color);
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(MessageTimer, this, &ASFPurchaseZone::ResetLabel, FMath::Max(MessageDuration, 0.1f), false);
	}
}

void ASFPurchaseZone::ResetLabel()
{
	Label->SetText(LOCTEXT("Idle", "Zone d'achat"));
	Label->SetTextRenderColor(FColor::White);
}

#undef LOCTEXT_NAMESPACE
