#include "SFMineralBase.h"
#include "SFComponentUtils.h"
#include "SFIngotBase.h"
#include "SFMineralData.h"
#include "SFSmeltingDamage.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Materials/MaterialInstanceDynamic.h"

/** Règle les valeurs données à l'apparition (avant FinishSpawning). */
void ASFMineralBase::InitSpawn(float InValue, float InHP, bool bInMeltable, float InWeight, float InFriction,
	float InSurvival, bool bInShiny, int32 InPurity)
{
	Value = InValue;
	HP = InHP;
	bMeltable = bInMeltable;
	Weight = InWeight;
	Friction = InFriction;
	SurvivalTime = InSurvival;
	bShiny = bInShiny;
	Purity = InPurity;
}

/** Event : initialise le minerai. */
void ASFMineralBase::BeginPlay()
{
	Super::BeginPlay();
	bEquippable = false;
	CurrentMineral = GetClass();
	Setup();
	SetActorRotation(FRotator(FMath::FRandRange(-180.f, 180.f), FMath::FRandRange(-180.f, 180.f),
		FMath::FRandRange(-180.f, 180.f)), ETeleportType::TeleportPhysics);
}

/** Active le compte à rebours si SurvivalTime est positif. */
void ASFMineralBase::Setup()
{
	bHasSurvival = SurvivalTime > 0.f;
}

/** Event : disparition après le temps de survie. */
void ASFMineralBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bHasSurvival)
	{
		SurvivalTime -= DeltaSeconds;
		if (SurvivalTime <= 0.f)
		{
			Destroy();
		}
	}
}

/** Event : dégâts reçus (fusion ou casse). */
float ASFMineralBase::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator,
	AActor* DamageCauser)
{
	const float Actual = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (Actual == 0.f)
	{
		return Actual;
	}
	Damage = Actual;

	const UClass* TypeClass = DamageEvent.DamageTypeClass.Get();
	if (TypeClass && TypeClass->IsChildOf(USFSmeltingDamage::StaticClass()))
	{
		if (MeltingValue < MeltingPoint)
		{
			MeltingValue += Damage;
			return Actual;
		}
		const UStaticMeshComponent* Mesh = GetItemMeshComponent();
		if (MeltedIngot && Mesh)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			AActor* Spawned = GetWorld()->SpawnActor<AActor>(MeltedIngot, Mesh->GetComponentTransform(), Params);
			if (ASFIngotBase* Ingot = Cast<ASFIngotBase>(Spawned))
			{
				Ingot->SetPurity(Purity);
				Ingot->CurrentHeat = MeltingPoint;
				Ingot->CaptureSmeltingHeat();
			}
		}
		Destroy();
	}
	else if (bBreakable)
	{
		HP -= Damage;
		if (HP <= 0.f)
		{
			Destroy();
		}
	}
	return Actual;
}

/** Event : données et apparence mises à jour à la construction. */
void ASFMineralBase::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyMineralData();
	UpdateGeodeVisuals();
}

/** Recopie la ligne de données choisie dans les propriétés du minerai. */
void ASFMineralBase::ApplyMineralData()
{
	const FSFMineralData* Row = MineralData.GetRow<FSFMineralData>(TEXT("ASFMineralBase::ApplyMineralData"));
	if (!Row)
	{
		return;
	}
	Value = Row->Value;
	Weight = Row->Weight;
	Friction = Row->Friction;
	bBreakable = Row->bBreakable;
	HP = Row->HP;
	bFriable = Row->bFriable;
	SurvivalTime = Row->SurvivalTime;
	bMeltable = Row->bMeltable;
	MeltingPoint = Row->MeltingPoint;
}

/** Applique pureté et brillance aux matériaux. */
void ASFMineralBase::UpdateGeodeVisuals()
{
	if (UStaticMeshComponent* Mesh = GetItemMeshComponent())
	{
		ShellMID = Mesh->CreateDynamicMaterialInstance(0);
	}
	if (UPrimitiveComponent* Core = SFFindComponent<UPrimitiveComponent>(this, TEXT("Core")))
	{
		CoreMID = Core->CreateDynamicMaterialInstance(0);
	}
	for (UMaterialInstanceDynamic* Material : { ShellMID.Get(), CoreMID.Get() })
	{
		if (Material)
		{
			Material->SetScalarParameterValue(TEXT("Purity"), static_cast<float>(Purity));
			Material->SetScalarParameterValue(TEXT("Shiny"), bShiny ? 1.f : 0.f);
		}
	}
}

/** Renvoie la valeur de vente (doublée si brillant). */
float ASFMineralBase::GetSellValue() const
{
	return Value * (bShiny ? 2.f : 1.f);
}

/** Change la pureté (0 à 10) et met à jour l'apparence. */
void ASFMineralBase::SetPurity(int32 NewPurity)
{
	Purity = FMath::Clamp(NewPurity, 0, 10);
	UpdateGeodeVisuals();
}
