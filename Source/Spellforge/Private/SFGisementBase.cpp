#include "SFGisementBase.h"
#include "SFBasicQuarry.h"
#include "SFComponentUtils.h"
#include "SFMineralBase.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

/** Event : remplit le gisement. */
void ASFGisementBase::BeginPlay()
{
	Super::BeginPlay();
	CurrentHP = MaxHP;
	DamageProgress = 0.f;
	bEmpty = false;
}

/** Event : dégâts reçus, fait tomber les minerais. */
float ASFGisementBase::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator,
	AActor* DamageCauser)
{
	const float Actual = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (Actual == 0.f || bEmpty)
	{
		return Actual;
	}
	const float Taken = FMath::Min(Actual, CurrentHP);
	CurrentHP = FMath::Clamp(CurrentHP - Taken, 0.f, MaxHP);
	DamageProgress += Taken;

	const bool bByHand = DamageCauser == UGameplayStatics::GetPlayerCharacter(this, 0);
	while (DamagePerMineral > 0.f && DamageProgress >= DamagePerMineral)
	{
		if (bByHand)
		{
			SpawnHandMineral();
		}
		else if (ASFBasicQuarry* Quarry = Cast<ASFBasicQuarry>(DamageCauser))
		{
			Quarry->SpawnMineral(CurrentMineral);
		}
		DamageProgress -= DamagePerMineral;
	}

	if (CurrentHP <= 0.f)
	{
		CurrentHP = 0.f;
		bEmpty = true;
		if (USceneComponent* Ore = SFFindComponent<USceneComponent>(this, TEXT("Ore1")))
		{
			Ore->SetVisibility(false, true);
		}
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, this, &ASFGisementBase::RefillDeposit, 5.f, false);
	}
	return Actual;
}

/** Fait apparaître un minerai (minage à la main). */
void ASFGisementBase::SpawnHandMineral()
{
	const USceneComponent* Point = SFFindComponent<USceneComponent>(this, TEXT("HeterogeneousVolume"));
	if (!CurrentMineral || !Point)
	{
		return;
	}
	const FTransform Transform = Point->GetComponentTransform();
	ASFMineralBase* Mineral = GetWorld()->SpawnActorDeferred<ASFMineralBase>(CurrentMineral, Transform, nullptr,
		nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (Mineral)
	{
		Mineral->InitSpawn(15.f, 0.f, false, 10.f, 1.f, 0.f, false, FMath::RandRange(0, 10));
		Mineral->FinishSpawning(Transform);
	}
}

/** Event : le gisement se régénère. */
void ASFGisementBase::RefillDeposit()
{
	CurrentHP = MaxHP;
	bEmpty = false;
	DamageProgress = 0.f;
	if (USceneComponent* Ore = SFFindComponent<USceneComponent>(this, TEXT("Ore1")))
	{
		Ore->SetVisibility(true, true);
	}
}
