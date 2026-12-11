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
	const FName DamageTaken = TEXT("DamageTaken");
	const FName Depleted = TEXT("Depleted");
	const FName ReformationElapsed = TEXT("ReformationElapsed");
}

namespace SFDepositRules
{
	// Tolérance sur les seuils, pour que des coups fractionnaires ne manquent pas une géode à une erreur d'arrondi près.
	constexpr float ThresholdTolerance = 1.e-3f;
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

	// TODO-DESIGN : valeur provisoire (seuils et puretés des couches)
	DepositLayers = { FSFDepositLayer(0.67f, 1, 3), FSFDepositLayer(0.34f, 3, 6), FSFDepositLayer(0.f, 6, 9) };
}

void ASFDeposit::BeginPlay()
{
	Super::BeginPlay();

	UpdateCracks();
	UpdateTickEnabled();

	if (bDepleted)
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

	AdvanceReformation(DeltaSeconds);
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
	return bDepleted ? 0.f : FMath::Max(0.f, GetMaxHealth() - DamageTaken);
}

int32 ASFDeposit::GetCurrentLayerIndex() const
{
	return bDepleted ? INDEX_NONE : FSFDepositLayer::FindIndexForHealthRatio(DepositLayers, GetHealth() / GetMaxHealth());
}

bool ASFDeposit::ApplyMiningDamage_Implementation(float Damage, float ShinyChance, AActor* Source)
{
	if (bDepleted || Damage <= 0.f || !OreType.IsValid())
	{
		return false;
	}

	const float MaxHealth = GetMaxHealth();
	const float GeodeCost = FMath::Max(1.f, HPPerGeode);
	const float PreviousDamage = DamageTaken;
	const int32 PreviousLayerIndex = GetCurrentLayerIndex();

	// État mis à jour avant toute diffusion : un écouteur peut rappeler le gisement sans risque.
	DamageTaken = FMath::Min(PreviousDamage + Damage, MaxHealth);
	if (DamageTaken >= MaxHealth - SFDepositRules::ThresholdTolerance)
	{
		DamageTaken = MaxHealth;
		bDepleted = true;
		ReformationElapsed = 0.f;
	}

	// Une géode par seuil franchi ; le reste des dégâts compte déjà pour la suivante.
	const int32 PreviousGeodes = FMath::FloorToInt32(PreviousDamage / GeodeCost + SFDepositRules::ThresholdTolerance);
	const int32 TotalGeodes = FMath::FloorToInt32(DamageTaken / GeodeCost + SFDepositRules::ThresholdTolerance);

	UpdateCracks();
	OnDepositHit(FMath::Max(0.f, MaxHealth - DamageTaken) / MaxHealth, Source);

	const ASFDrill* Drill = Cast<ASFDrill>(Source);
	const USceneComponent* SpawnPoint = Drill ? Drill->GetEjectPoint() : GeodeSpawnPoint.Get();
	const float SpawnSpeed = Drill ? Drill->GetEjectSpeed() : EjectSpeed;

	bool bSpawned = false;
	for (int32 GeodeIndex = PreviousGeodes; GeodeIndex < TotalGeodes; ++GeodeIndex)
	{
		// La couche est celle de la tranche de PV qui a donné cette géode, quel que soit l'outil.
		const float SliceStartRatio = 1.f - (GeodeIndex * GeodeCost) / MaxHealth;
		const int32 LayerIndex = FSFDepositLayer::FindIndexForHealthRatio(DepositLayers, SliceStartRatio);
		const int32 Purity = DepositLayers.IsValidIndex(LayerIndex) ? DepositLayers[LayerIndex].RollPurity() : 0;
		const bool bShiny = ShinyChance >= 1.f || FMath::FRand() < ShinyChance;
		const FSFOreInstance Ore(OreType, Purity, bShiny);

		ASFGeode* Geode = SpawnGeode(Ore, SpawnPoint, SpawnSpeed);
		if (!Geode)
		{
			continue;
		}
		bSpawned = true;
		OnGeodeExtracted(Geode, Source);

		if (const UGameInstance* GameInstance = GetGameInstance())
		{
			if (USFEventsSubsystem* Events = GameInstance->GetSubsystem<USFEventsSubsystem>())
			{
				Events->BroadcastOreMined(Ore, this);
			}
		}
	}

	NotifyHealthChanged(PreviousLayerIndex, false);
	return bSpawned;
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

void ASFDeposit::AdvanceReformation(float DeltaSeconds)
{
	if (!bDepleted || ReformationDelay <= 0.f || DeltaSeconds <= 0.f)
	{
		return;
	}

	ReformationElapsed += DeltaSeconds;
	if (ReformationElapsed < ReformationDelay)
	{
		return;
	}

	bDepleted = false;
	DamageTaken = 0.f;
	ReformationElapsed = 0.f;

	UpdateCracks();
	NotifyHealthChanged(INDEX_NONE, true);
}

void ASFDeposit::NotifyHealthChanged(int32 PreviousLayerIndex, bool bWasDepleted)
{
	UpdateTickEnabled();

	if (bDepleted)
	{
		if (!bWasDepleted)
		{
			OnDepositDepleted();
		}
		return;
	}

	if (bWasDepleted)
	{
		OnDepositRespawned();
	}

	const int32 LayerIndex = GetCurrentLayerIndex();
	if (bWasDepleted || LayerIndex != PreviousLayerIndex)
	{
		OnDepositLayerChanged(LayerIndex);
	}
}

void ASFDeposit::UpdateCracks()
{
	const float CrackAmount = bDepleted ? 1.f : FMath::Clamp(DamageTaken / GetMaxHealth(), 0.f, 1.f);

	TInlineComponentArray<UMeshComponent*> Meshes(this);
	for (UMeshComponent* MeshComponent : Meshes)
	{
		MeshComponent->SetScalarParameterValueOnMaterials(CrackParameterName, CrackAmount);
	}
}

void ASFDeposit::UpdateTickEnabled()
{
	SetActorTickEnabled(bDepleted && ReformationDelay > 0.f);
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
	Record.Values.Add(SFDepositSave::DamageTaken, LexToString(DamageTaken));
	Record.Values.Add(SFDepositSave::Depleted, LexToString(bDepleted));
	Record.Values.Add(SFDepositSave::ReformationElapsed, LexToString(ReformationElapsed));
	SaveGame->SetRecord(Record);
}

void ASFDeposit::ReadFromSave_Implementation(const USFSaveGame* SaveGame)
{
	if (!SaveGame)
	{
		return;
	}

	const int32 PreviousLayerIndex = GetCurrentLayerIndex();
	const bool bWasDepleted = bDepleted;

	DamageTaken = 0.f;
	bDepleted = false;
	ReformationElapsed = 0.f;

	FSFSaveRecord Record;
	if (SaveGame->FindRecord(USFSaveGame::MakeActorRecordId(this), Record))
	{
		const float MaxHealth = GetMaxHealth();
		if (const FString* Value = Record.Values.Find(SFDepositSave::DamageTaken))
		{
			DamageTaken = FMath::Clamp(FCString::Atof(**Value), 0.f, MaxHealth);
		}
		if (const FString* Value = Record.Values.Find(SFDepositSave::Depleted))
		{
			bDepleted = FCString::ToBool(**Value);
		}
		if (const FString* Value = Record.Values.Find(SFDepositSave::ReformationElapsed))
		{
			ReformationElapsed = FMath::Max(0.f, FCString::Atof(**Value));
		}

		// Les PV maximaux ont pu baisser depuis la sauvegarde : un gisement à 0 PV doit être épuisé.
		if (bDepleted || DamageTaken >= MaxHealth)
		{
			bDepleted = true;
			DamageTaken = MaxHealth;
		}
	}

	// Avant BeginPlay, c'est BeginPlay qui applique l'état aux visuels.
	if (HasActorBegunPlay())
	{
		UpdateCracks();
		NotifyHealthChanged(PreviousLayerIndex, bWasDepleted);
	}
}
