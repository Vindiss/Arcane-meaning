// SpellForge - minage (sf-03) : foreuse.

#include "Mining/SFDrill.h"

#include "Components/ArrowComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/SFGameplayTags.h"
#include "Core/SFMineable.h"
#include "Core/SFProgressionSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Mining/SFDeposit.h"

ASFDrill::ASFDrill()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);

	EjectPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("EjectPoint"));
	EjectPoint->SetupAttachment(Mesh);
	EjectPoint->SetRelativeLocationAndRotation(FVector(100.f, 0.f, 50.f), FRotator(30.f, 0.f, 0.f));

	// TODO-DESIGN : valeur provisoire (docs/balancing/propositions-demo.md §2)
	DamagePerSecondByLevel = { 20.f, 30.f, 45.f };
	ShinyChanceByLevel = { 0.05f, 0.10f, 0.15f };
}

void ASFDrill::BeginPlay()
{
	Super::BeginPlay();

	UpdateTimer();
}

const USceneComponent* ASFDrill::GetEjectPoint() const
{
	return EjectPoint;
}

void ASFDrill::SetDrillActive(bool bNewActive)
{
	bDrillActive = bNewActive;
	UpdateTimer();
	if (!bDrillActive)
	{
		SetMining(false);
	}
}

void ASFDrill::UpdateTimer()
{
	if (!GetWorld())
	{
		return;
	}

	FTimerManager& Timers = GetWorldTimerManager();
	if (!bDrillActive)
	{
		Timers.ClearTimer(DrillTimer);
	}
	else if (!Timers.IsTimerActive(DrillTimer))
	{
		Timers.SetTimer(DrillTimer, this, &ASFDrill::OnDrillTimer, FMath::Max(0.05f, HitInterval), true);
	}
}

void ASFDrill::OnDrillTimer()
{
	PerformDrillHit();
}

float ASFDrill::GetDamagePerSecondForLevel(int32 Level) const
{
	return DamagePerSecondByLevel.IsEmpty() ? 0.f : DamagePerSecondByLevel[FMath::Clamp(Level, 0, DamagePerSecondByLevel.Num() - 1)];
}

float ASFDrill::GetShinyChanceForLevel(int32 Level) const
{
	return ShinyChanceByLevel.IsEmpty() ? 0.f : ShinyChanceByLevel[FMath::Clamp(Level, 0, ShinyChanceByLevel.Num() - 1)];
}

int32 ASFDrill::GetUpgradeLevel(const FGameplayTag& UpgradeTag) const
{
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (const USFProgressionSubsystem* Progression = GameInstance->GetSubsystem<USFProgressionSubsystem>())
		{
			return Progression->GetUpgradeLevel(UpgradeTag);
		}
	}
	return 0;
}

AActor* ASFDrill::FindMineableBelow() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	const FVector Up = GetActorUpVector();
	const FVector Start = GetActorLocation() + Up * DetectionStartHeight;
	const FVector End = GetActorLocation() - Up * DetectionDistance;

	// Requête par type d'objet : les géodes (SF_Ore) tombées sous la foreuse ne masquent pas le gisement.
	FCollisionObjectQueryParams ObjectTypes;
	ObjectTypes.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectTypes.AddObjectTypesToQuery(ECC_WorldDynamic);

	const FCollisionQueryParams Params(SCENE_QUERY_STAT(SFDrillDetection), false, this);

	TArray<FHitResult> Hits;
	World->LineTraceMultiByObjectType(Hits, Start, End, ObjectTypes, Params);
	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (HitActor && HitActor->Implements<USFMineable>())
		{
			return HitActor;
		}
	}
	return nullptr;
}

bool ASFDrill::PerformDrillHit()
{
	if (!bDrillActive)
	{
		return false;
	}

	AActor* Target = FindMineableBelow();
	const ASFDeposit* Deposit = Cast<ASFDeposit>(Target);
	const bool bCanMine = Target && !(Deposit && Deposit->IsDepleted());
	SetMining(bCanMine);
	if (!bCanMine)
	{
		return false;
	}

	const float Damage = GetDamagePerSecondForLevel(GetUpgradeLevel(SFGameplayTags::Upgrade_Drill_Damage)) * HitInterval;
	const float ShinyChance = GetShinyChanceForLevel(GetUpgradeLevel(SFGameplayTags::Upgrade_Drill_Shiny));
	return ISFMineable::Execute_ApplyMiningDamage(Target, Damage, ShinyChance, this);
}

void ASFDrill::SetMining(bool bNewMining)
{
	if (bMining != bNewMining)
	{
		bMining = bNewMining;
		OnDrillMiningChanged(bMining);
	}
}
