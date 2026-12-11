// SpellForge - minage (sf-03) : gisement.

#include "Mining/SFDeposit.h"

#include "Components/ArrowComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/SFDataTableRows.h"
#include "Core/SFEventsSubsystem.h"
#include "Core/SFGameplayTags.h"
#include "Core/SFOreLibrary.h"
#include "Core/SFSaveGame.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Mining/SFDrill.h"
#include "Mining/SFGeode.h"

namespace SFDepositSave
{
	// Clés de l'enregistrement de sauvegarde d'un gisement.
	const FName Category = TEXT("Deposit");
	const FName ConsumedUnits = TEXT("ConsumedUnits");
	const FName RechargeElapsed = TEXT("RechargeElapsed");
	const FName DamageTaken = TEXT("DamageTaken");
}

ASFDeposit::ASFDeposit()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	GeodeSpawnPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("GeodeSpawnPoint"));
	GeodeSpawnPoint->SetupAttachment(RootComponent);
	GeodeSpawnPoint->SetRelativeLocationAndRotation(FVector(60.f, 0.f, 100.f), FRotator(45.f, 0.f, 0.f));

	OreType = SFGameplayTags::Ore_Coal;
	GeodeClass = ASFGeode::StaticClass();

	// TODO-DESIGN : valeur provisoire (docs/balancing/propositions-demo.md §4, gisement de charbon)
	ReserveConfig.Layers = { FSFDepositLayer(6, 1, 3), FSFDepositLayer(6, 3, 6), FSFDepositLayer(3, 6, 9) };
}

void ASFDeposit::BeginPlay()
{
	Super::BeginPlay();

	UpdateCracks();
	UpdateTickEnabled();

	if (IsDepleted())
	{
		OnDepositDepleted();
	}
	else
	{
		OnDepositLayerChanged(GetCurrentLayerIndex());
	}
}

void ASFDeposit::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AdvanceRecharge(DeltaSeconds);
}

float ASFDeposit::GetMaxHealth() const
{
	FSFOreDefinition Definition;
	if (USFOreLibrary::GetOreDefinition(OreType, Definition) && Definition.DepositHP > 0.f)
	{
		return Definition.DepositHP;
	}
	return FMath::Max(1.f, FallbackMaxHealth);
}

float ASFDeposit::GetHealth() const
{
	return FMath::Max(0.f, GetMaxHealth() - DamageTaken);
}

bool ASFDeposit::ApplyMiningDamage_Implementation(float Damage, float ShinyChance, AActor* Source)
{
	if (Damage <= 0.f || !OreType.IsValid() || ReserveConfig.GetCapacity() <= 0)
	{
		return false;
	}

	const ASFDrill* Drill = Cast<ASFDrill>(Source);
	if (!Drill && IsDepleted())
	{
		return false;
	}

	const float MaxHealth = GetMaxHealth();
	if (DamageTaken + Damage < MaxHealth)
	{
		DamageTaken += Damage;
		UpdateCracks();
		OnDepositHit(GetHealth() / MaxHealth, Source);
		return false;
	}

	// La couche donne la pureté ; la foreuse reste par défaut sur la première (voir ASFDrill::bFollowDepositLayer).
	const int32 PreviousLayerIndex = GetCurrentLayerIndex();
	int32 PurityLayerIndex = PreviousLayerIndex;
	if (PurityLayerIndex == INDEX_NONE || (Drill && !Drill->FollowsDepositLayer()))
	{
		PurityLayerIndex = 0;
	}

	const FSFOreInstance Ore(OreType, ReserveConfig.Layers[PurityLayerIndex].RollPurity(), FMath::FRand() < ShinyChance);

	ASFGeode* Geode = Drill
		? SpawnGeode(Ore, Drill->GetEjectPoint(), Drill->GetEjectSpeed())
		: SpawnGeode(Ore, GeodeSpawnPoint, EjectSpeed);
	if (!Geode)
	{
		return false;
	}

	// État mis à jour avant toute diffusion : un écouteur peut rappeler le gisement sans risque.
	DamageTaken = 0.f;
	const bool bConsumed = !Drill && Reserve.ConsumeUnit(ReserveConfig);

	UpdateCracks();
	OnDepositHit(0.f, Source);
	OnGeodeExtracted(Geode, Source);

	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (USFEventsSubsystem* Events = GameInstance->GetSubsystem<USFEventsSubsystem>())
		{
			Events->BroadcastOreMined(Ore, this);
		}
	}

	if (bConsumed)
	{
		NotifyReserveChanged(PreviousLayerIndex);
	}
	return true;
}

ASFGeode* ASFDeposit::SpawnGeode(const FSFOreInstance& Ore, const USceneComponent* Point, float Speed)
{
	UWorld* World = GetWorld();
	if (!World || !GeodeClass || !Point)
	{
		return nullptr;
	}

	const FTransform SpawnTransform(Point->GetComponentRotation(), Point->GetComponentLocation());
	ASFGeode* Geode = World->SpawnActorDeferred<ASFGeode>(GeodeClass, SpawnTransform, this, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Geode)
	{
		return nullptr;
	}

	Geode->InitializeFromOre(Ore);
	Geode->FinishSpawning(SpawnTransform);
	Geode->Launch(Point->GetForwardVector() * Speed);
	return Geode;
}

void ASFDeposit::AdvanceRecharge(float DeltaSeconds)
{
	const int32 PreviousLayerIndex = GetCurrentLayerIndex();
	if (!Reserve.Advance(ReserveConfig, DeltaSeconds))
	{
		return;
	}

	// Un gisement reformé d'un bloc revient intact.
	if (ReserveConfig.RechargeMode == ESFDepositRechargeMode::Reformation)
	{
		DamageTaken = 0.f;
		UpdateCracks();
	}
	NotifyReserveChanged(PreviousLayerIndex);
}

void ASFDeposit::NotifyReserveChanged(int32 PreviousLayerIndex)
{
	UpdateTickEnabled();

	const int32 LayerIndex = GetCurrentLayerIndex();
	if (LayerIndex == INDEX_NONE)
	{
		if (PreviousLayerIndex != INDEX_NONE)
		{
			OnDepositDepleted();
		}
		return;
	}

	if (PreviousLayerIndex == INDEX_NONE)
	{
		OnDepositRespawned();
	}
	if (PreviousLayerIndex != LayerIndex)
	{
		OnDepositLayerChanged(LayerIndex);
	}
}

void ASFDeposit::UpdateCracks()
{
	const float CrackAmount = FMath::Clamp(DamageTaken / GetMaxHealth(), 0.f, 1.f);

	TInlineComponentArray<UMeshComponent*> Meshes(this);
	for (UMeshComponent* MeshComponent : Meshes)
	{
		MeshComponent->SetScalarParameterValueOnMaterials(CrackParameterName, CrackAmount);
	}
}

void ASFDeposit::UpdateTickEnabled()
{
	SetActorTickEnabled(Reserve.IsRecharging(ReserveConfig));
}

void ASFDeposit::WriteToSave_Implementation(USFSaveGame* SaveGame)
{
	if (!SaveGame)
	{
		return;
	}

	FSFSaveRecord Record;
	Record.RecordId = USFSaveGame::MakeActorRecordId(this);
	Record.Category = SFDepositSave::Category;
	Record.Transform = GetActorTransform();
	Record.Values.Add(SFDepositSave::ConsumedUnits, LexToString(Reserve.ConsumedUnits));
	Record.Values.Add(SFDepositSave::RechargeElapsed, LexToString(Reserve.RechargeElapsed));
	Record.Values.Add(SFDepositSave::DamageTaken, LexToString(DamageTaken));
	SaveGame->SetRecord(Record);
}

void ASFDeposit::ReadFromSave_Implementation(const USFSaveGame* SaveGame)
{
	if (!SaveGame)
	{
		return;
	}

	const int32 PreviousLayerIndex = GetCurrentLayerIndex();

	Reserve = FSFDepositReserve();
	DamageTaken = 0.f;

	FSFSaveRecord Record;
	if (SaveGame->FindRecord(USFSaveGame::MakeActorRecordId(this), Record))
	{
		if (const FString* Value = Record.Values.Find(SFDepositSave::ConsumedUnits))
		{
			Reserve.ConsumedUnits = FMath::Clamp(FCString::Atoi(**Value), 0, ReserveConfig.GetCapacity());
		}
		if (const FString* Value = Record.Values.Find(SFDepositSave::RechargeElapsed))
		{
			Reserve.RechargeElapsed = FMath::Max(0.f, FCString::Atof(**Value));
		}
		if (const FString* Value = Record.Values.Find(SFDepositSave::DamageTaken))
		{
			DamageTaken = FMath::Max(0.f, FCString::Atof(**Value));
		}
	}

	// Avant BeginPlay, c'est BeginPlay qui applique l'état aux visuels.
	if (HasActorBegunPlay())
	{
		UpdateCracks();
		NotifyReserveChanged(PreviousLayerIndex);
	}
}
