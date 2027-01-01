#include "SFDepositV2.h"
#include "SFSoundVariants.h"
#include "SFBasicQuarry.h"
#include "SFComponentUtils.h"
#include "SFDepositDebris.h"
#include "SFMineralBase.h"
#include "SFMineralData.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Engine/StaticMesh.h"

/** Event : données appliquées et couche extérieure affichée à la construction. */
void ASFDepositV2::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyDepositData();
	if (!DepositData.IsNull() && MeshOuter)
	{
		if (UStaticMeshComponent* Mesh = SFFindComponent<UStaticMeshComponent>(this, TEXT("Mesh")))
		{
			Mesh->SetStaticMesh(MeshOuter);
		}
	}
}

/** Recopie la ligne de données choisie dans les propriétés du gisement. */
void ASFDepositV2::ApplyDepositData()
{
	const FSFDepositData* Row = DepositData.GetRow<FSFDepositData>(TEXT("ASFDepositV2::ApplyDepositData"));
	if (!Row)
	{
		return;
	}
	if (Row->MineralClass)
	{
		MineralClass = Row->MineralClass;
	}
	TotalHP = Row->TotalHP;
	GeodeEveryHP = Row->GeodeEveryHP;
	RespawnDelay = Row->RespawnDelay;
	EjectSpeed = Row->EjectSpeed;
	OuterLayerMinPercent = Row->OuterLayerMinPercent;
	IntermediateLayerMinPercent = Row->IntermediateLayerMinPercent;
	PurityOuter = Row->PurityOuter;
	PurityIntermediate = Row->PurityIntermediate;
	PurityCore = Row->PurityCore;
	PurityJitter = Row->PurityJitter;
	PickaxeShinyChance = Row->PickaxeShinyChance;
	DrillShinyChance = Row->DrillShinyChance;
	DebrisCount = Row->DebrisCount;
	MeshOuter = Row->MeshOuter;
	MeshIntermediate = Row->MeshIntermediate;
	MeshCore = Row->MeshCore;
	DebrisMeshes = Row->DebrisMeshes;
}

/** Event : remet les points de vie au total. */
void ASFDepositV2::BeginPlay()
{
	Super::BeginPlay();
	CurrentHP = TotalHP;
}

/** Event : dégâts reçus de la pioche ou de la foreuse. */
float ASFDepositV2::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator,
	AActor* DamageCauser)
{
	const float Actual = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (Actual == 0.f || bDepleted)
	{
		return Actual;
	}
	const ASFBasicQuarry* Quarry = Cast<ASFBasicQuarry>(DamageCauser);
	const USceneComponent* Point = Quarry
		? SFFindComponent<USceneComponent>(Quarry, TEXT("Eject"))
		: SFFindComponent<USceneComponent>(this, TEXT("GeodeSpawn"));
	CurrentShinyChance = Quarry ? DrillShinyChance : PickaxeShinyChance;
	bFromDrill = Quarry != nullptr;
	SpawnXform = Point ? Point->GetComponentTransform() : GetActorTransform();
	if (Quarry && Point)
	{
		EjectDir = Point->GetForwardVector();
	}

	if (!Quarry)
	{
		UGameplayStatics::PlaySoundAtLocation(this, SFPickSound(HitSounds, LastHitSound), GetActorLocation(),
			FRotator::ZeroRotator, 0.7f, FMath::FRandRange(0.94f, 1.06f), 0.f, HitAttenuation);
	}

	ProcessDamage(Actual);
	if (bDepleted)
	{
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, this, &ASFDepositV2::Respawn, FMath::Max(RespawnDelay, 0.01f), false);
	}
	return Actual;
}

/** Retire les PV, fait tomber les géodes et met à jour la couche. */
void ASFDepositV2::ProcessDamage(float Damage)
{
	const float Taken = FMath::Min(Damage, CurrentHP);
	HPAccum += Taken;
	if (!bEndless)
	{
		CurrentHP -= Taken;
	}
	const int32 Count = GeodeEveryHP > 0.f ? FMath::TruncToInt(HPAccum / GeodeEveryHP) : 0;
	for (int32 Index = 1; Index <= Count; ++Index)
	{
		SpawnGeode();
	}
	if (GeodeEveryHP > 0.f)
	{
		HPAccum -= FMath::TruncToInt(HPAccum / GeodeEveryHP) * GeodeEveryHP;
	}
	UpdateStage();
	if (CurrentHP <= 0.f)
	{
		Deplete();
	}
}

/** Fait tomber une géode. */
void ASFDepositV2::SpawnGeode()
{
	if (!MineralClass)
	{
		return;
	}
	ASFMineralBase* Mineral = GetWorld()->SpawnActorDeferred<ASFMineralBase>(MineralClass, SpawnXform, nullptr,
		nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Mineral)
	{
		return;
	}
	Mineral->InitSpawn(15.f, 1.f, false, 10.f, 1.f, -1.f, false, 10);
	Mineral->FinishSpawning(SpawnXform);

	Mineral->bShiny = FMath::FRand() < CurrentShinyChance;
	const int32 Base = bEndless || Stage >= 2 ? PurityCore : (Stage >= 1 ? PurityIntermediate : PurityOuter);
	const float Purity = FMath::Clamp(static_cast<float>(Base + FMath::RandRange(-PurityJitter, PurityJitter)), 0.f, 10.f);
	Mineral->SetPurity(FMath::RoundToInt(Purity));
	Mineral->UpdateGeodeVisuals();
	if (bEndless)
	{
		// Même règle que les filons : le chariot de vente vend « Value », donc un minerai pur doit y valoir plus.
		Mineral->Value *= FMath::Lerp(HeartValueAtPurityZero, HeartValueAtPurityMax, Mineral->Purity / 10.f);
	}

	if (bFromDrill)
	{
		if (UStaticMeshComponent* Mesh = Mineral->GetItemMeshComponent())
		{
			Mesh->SetPhysicsLinearVelocity(EjectDir * EjectSpeed);
		}
		UGameplayStatics::PlaySoundAtLocation(this, PopSound, Mineral->GetActorLocation(), FRotator::ZeroRotator, 0.7f,
			FMath::FRandRange(0.9f, 1.2f), 0.f, PopAttenuation);
	}
}

/** Crée un débris physique. */
void ASFDepositV2::SpawnOneDebris(const FVector& Location, int32 MeshIndex, const FVector& Impulse, float Life)
{
	if (!DebrisClass || !DebrisMeshes.IsValidIndex(MeshIndex))
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ASFDepositDebris* Debris = GetWorld()->SpawnActor<ASFDepositDebris>(DebrisClass, Location, FRotator::ZeroRotator, Params))
	{
		Debris->Setup(DebrisMeshes[MeshIndex], Impulse, Life);
	}
}

/** Gerbe de débris au changement de couche. */
void ASFDepositV2::SpawnDebris(int32 NewStage)
{
	const USceneComponent* Point = SFFindComponent<USceneComponent>(this, TEXT("GeodeSpawn"));
	if (!Point)
	{
		return;
	}
	const int32 MinMesh = NewStage >= 2 ? 6 : 0;
	const int32 MaxMesh = NewStage >= 2 ? 15 : 11;
	for (int32 Index = 0; Index < DebrisCount; ++Index)
	{
		const FVector Offset(FMath::FRandRange(-70.f, 70.f), FMath::FRandRange(-70.f, 70.f), FMath::FRandRange(0.f, 50.f));
		const FVector Impulse(FMath::FRandRange(-350.f, 350.f), FMath::FRandRange(-350.f, 350.f), FMath::FRandRange(150.f, 450.f));
		SpawnOneDebris(Point->GetComponentLocation() + Offset, FMath::RandRange(MinMesh, MaxMesh), Impulse, 8.f);
	}
}

/** Fragments au sol pendant la réapparition. */
void ASFDepositV2::SpawnPebbles()
{
	for (int32 Index = 0; Index <= 5; ++Index)
	{
		const FVector Offset(FMath::FRandRange(-75.f, 75.f), FMath::FRandRange(-65.f, 65.f), -6.f);
		SpawnOnePebble(GetActorLocation() + Offset, FMath::RandRange(12, 15), RespawnDelay);
	}
}

/** Crée un fragment fixe. */
void ASFDepositV2::SpawnOnePebble(const FVector& Location, int32 MeshIndex, float Life)
{
	if (!DebrisClass || !DebrisMeshes.IsValidIndex(MeshIndex))
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ASFDepositDebris* Debris = GetWorld()->SpawnActor<ASFDepositDebris>(DebrisClass, Location, FRotator::ZeroRotator, Params))
	{
		Debris->SetupStatic(DebrisMeshes[MeshIndex], Life);
	}
}

/** Change le mesh quand la couche change. */
void ASFDepositV2::OnStageChanged(int32 NewStage)
{
	UStaticMeshComponent* Mesh = SFFindComponent<UStaticMeshComponent>(this, TEXT("Mesh"));
	if (!Mesh || (NewStage != 1 && NewStage != 2))
	{
		return;
	}
	Mesh->SetStaticMesh(NewStage == 1 ? MeshIntermediate : MeshCore);
	SpawnDebris(NewStage);
}

/** Calcule la couche selon le pourcentage de PV. */
void ASFDepositV2::UpdateStage()
{
	const float Percent = TotalHP > 0.f ? CurrentHP / TotalHP * 100.f : 0.f;
	const int32 NewStage = Percent >= OuterLayerMinPercent ? 0 : (Percent >= IntermediateLayerMinPercent ? 1 : 2);
	if (NewStage != Stage)
	{
		Stage = NewStage;
		OnStageChanged(NewStage);
	}
}

/** Épuise le gisement. */
void ASFDepositV2::Deplete()
{
	bDepleted = true;
	if (UStaticMeshComponent* Mesh = SFFindComponent<UStaticMeshComponent>(this, TEXT("Mesh")))
	{
		Mesh->SetVisibility(false);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	SpawnPebbles();
}

/** Event : le gisement réapparaît. */
void ASFDepositV2::Respawn()
{
	CurrentHP = TotalHP;
	HPAccum = 0.f;
	Stage = 0;
	bDepleted = false;
	if (UStaticMeshComponent* Mesh = SFFindComponent<UStaticMeshComponent>(this, TEXT("Mesh")))
	{
		Mesh->SetStaticMesh(MeshOuter);
		Mesh->SetVisibility(true);
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
}
