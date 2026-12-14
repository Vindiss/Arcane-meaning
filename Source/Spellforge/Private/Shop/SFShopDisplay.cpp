// SpellForge - boutique (sf-05) : présentoir.

#include "Shop/SFShopDisplay.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/SFOreLibrary.h"
#include "Core/SFProgressionSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Shop/SFShopItem.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "SFShopDisplay"

ASFShopDisplay::ASFShopDisplay()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.5f;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Pedestal = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pedestal"));
	Pedestal->SetupAttachment(RootComponent);
	Pedestal->SetRelativeLocation(FVector(0.f, 0.f, 50.f));
	Pedestal->SetRelativeScale3D(FVector(0.6f, 0.6f, 1.f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Pedestal->SetStaticMesh(Cube.Object);
	}
	Pedestal->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	ItemSpawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("ItemSpawnPoint"));
	ItemSpawnPoint->SetupAttachment(RootComponent);
	ItemSpawnPoint->SetRelativeLocation(FVector(0.f, 0.f, 125.f));

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(RootComponent);
	Label->SetRelativeLocation(FVector(35.f, 0.f, 190.f));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(14.f);

	ItemActorClass = ASFShopItem::StaticClass();
}

void ASFShopDisplay::SetProgression(USFProgressionSubsystem* InProgression)
{
	if (Progression)
	{
		Progression->OnItemUnlocked.RemoveDynamic(this, &ASFShopDisplay::HandleItemUnlocked);
		Progression->OnUpgradeChanged.RemoveDynamic(this, &ASFShopDisplay::HandleUpgradeChanged);
		Progression->OnObjectiveProgressChanged.RemoveDynamic(this, &ASFShopDisplay::HandleObjectiveProgress);
	}

	Progression = InProgression;

	if (Progression)
	{
		Progression->OnItemUnlocked.AddDynamic(this, &ASFShopDisplay::HandleItemUnlocked);
		Progression->OnUpgradeChanged.AddDynamic(this, &ASFShopDisplay::HandleUpgradeChanged);
		Progression->OnObjectiveProgressChanged.AddDynamic(this, &ASFShopDisplay::HandleObjectiveProgress);
	}
}

void ASFShopDisplay::BeginPlay()
{
	Super::BeginPlay();

	if (!Progression)
	{
		const UGameInstance* GameInstance = GetGameInstance();
		SetProgression(GameInstance ? GameInstance->GetSubsystem<USFProgressionSubsystem>() : nullptr);
	}
	RefreshDisplay();
}

void ASFShopDisplay::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetProgression(nullptr);
	Super::EndPlay(EndPlayReason);
}

void ASFShopDisplay::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	RefreshDisplay();
}

ASFShopItem* ASFShopDisplay::GetSpawnedItem() const
{
	return SpawnedItem.Get();
}

void ASFShopDisplay::RefreshDisplay()
{
	Label->SetText(BuildLabel());

	FSFShopItemRow Row;
	FName ItemId;
	const bool bAvailable = USFShopLibrary::GetShopRow(ArticleRow, Row, ItemId)
		&& USFShopLibrary::GetOfferState(Row, ItemId, Progression) == ESFShopOfferState::Available;

	ASFShopItem* Item = SpawnedItem.Get();
	if (!bAvailable)
	{
		if (Item)
		{
			Item->Destroy();
			SpawnedItem.Reset();
		}
		return;
	}

	const FVector SpawnLocation = ItemSpawnPoint->GetComponentLocation();
	if (Item)
	{
		if (!Item->IsHeld() && FVector::DistSquared(Item->GetActorLocation(), SpawnLocation) > FMath::Square(MaxItemDistance))
		{
			Item->ResetTo(SpawnLocation);
		}
		return;
	}

	UClass* Class = ItemActorClass ? ItemActorClass.Get() : ASFShopItem::StaticClass();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Item = GetWorld()->SpawnActor<ASFShopItem>(Class, SpawnLocation, FRotator::ZeroRotator, Params);
	if (Item)
	{
		Item->InitializeItem(ArticleRow, ItemDisplayMesh);
		SpawnedItem = Item;
		OnItemAppeared(Item);
	}
}

FText ASFShopDisplay::BuildLabel() const
{
	FSFShopItemRow Row;
	FName ItemId;
	if (!USFShopLibrary::GetShopRow(ArticleRow, Row, ItemId))
	{
		return FText::GetEmpty();
	}

	const int64 Price = Row.ComputePrice(Progression ? Progression->GetPurchaseCount(ItemId) : 0);
	FText Detail;
	switch (USFShopLibrary::GetOfferState(Row, ItemId, Progression))
	{
	case ESFShopOfferState::Available:
		Detail = FText::Format(LOCTEXT("Price", "{0} pièces"), FText::AsNumber(Price));
		break;
	case ESFShopOfferState::Locked:
	{
		const FSFDeliveryObjective& Objective = Row.UnlockObjective;
		FSFOreDefinition Ore;
		const FText OreName = USFOreLibrary::GetOreDefinition(Objective.OreType, Ore)
			? Ore.DisplayName : FText::FromName(Objective.OreType.GetTagName());
		Detail = FText::Format(LOCTEXT("Locked", "Livrer {0} : {1}/{2} (pureté min. {3})\nPuis {4} pièces"),
			OreName, FText::AsNumber(Progression->GetObjectiveProgress(ItemId)), FText::AsNumber(Objective.Quantity),
			FText::AsNumber(Objective.MinPurity), FText::AsNumber(Price));
		break;
	}
	case ESFShopOfferState::NeedsPreviousLevel:
		Detail = LOCTEXT("Previous", "Acheter d'abord le niveau précédent");
		break;
	case ESFShopOfferState::SoldOut:
		Detail = LOCTEXT("SoldOut", "Déjà acheté");
		break;
	default:
		Detail = LOCTEXT("Unavailable", "Indisponible");
		break;
	}
	return FText::Format(LOCTEXT("Label", "{0}\n{1}"), Row.DisplayName, Detail);
}

void ASFShopDisplay::Interact_Implementation(AActor* InteractingActor)
{
	ASFShopItem* Item = SpawnedItem.Get();
	if (Item && !Item->IsHeld())
	{
		Item->ResetTo(ItemSpawnPoint->GetComponentLocation());
	}
}

FText ASFShopDisplay::GetInteractionText_Implementation() const
{
	return BuildLabel();
}

bool ASFShopDisplay::CanInteract_Implementation(AActor* InteractingActor) const
{
	const ASFShopItem* Item = SpawnedItem.Get();
	return Item && !Item->IsHeld();
}

void ASFShopDisplay::HandleItemUnlocked(FName ItemId)
{
	RefreshDisplay();
}

void ASFShopDisplay::HandleUpgradeChanged(FGameplayTag UpgradeTag, int32 NewLevel)
{
	RefreshDisplay();
}

void ASFShopDisplay::HandleObjectiveProgress(FName ItemId, int32 Delivered, int32 Required)
{
	RefreshDisplay();
}

#undef LOCTEXT_NAMESPACE
