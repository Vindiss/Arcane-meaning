#include "SFElevator.h"
#include "SFComponentUtils.h"
#include "SFGameInstance.h"
#include "SFMineralBase.h"
#include "Components/ShapeComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Sound/SoundBase.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

/** Active le Tick. */
ASFElevator::ASFElevator()
{
	PrimaryActorTick.bCanEverTick = true;
}

/** Event : construit la chaîne. */
void ASFElevator::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (!ChainMesh || !GetRootComponent())
	{
		return;
	}
	FVector Location = ChainLocation;
	for (int32 Index = 0; Index <= 50; ++Index)
	{
		Location += FVector(0.f, 0.f, 75.f);
		UStaticMeshComponent* Link = NewObject<UStaticMeshComponent>(this);
		Link->CreationMethod = EComponentCreationMethod::UserConstructionScript;
		Link->SetStaticMesh(ChainMesh);
		for (int32 Slot = 0; Slot < ChainMaterials.Num(); ++Slot)
		{
			Link->SetMaterial(Slot, ChainMaterials[Slot]);
		}
		Link->SetCollisionProfileName(ChainCollisionProfile);
		Link->SetupAttachment(GetRootComponent());
		Link->SetRelativeLocation(Location);
		Link->RegisterComponent();
	}
}

/** Event : mémorise la position de départ et branche la zone. */
void ASFElevator::BeginPlay()
{
	Super::BeginPlay();
	InitLocation = GetActorLocation();
	if (UShapeComponent* Box = SFFindComponent<UShapeComponent>(this, TEXT("Box")))
	{
		Box->OnComponentBeginOverlap.AddUniqueDynamic(this, &ASFElevator::OnBoxBeginOverlap);
		Box->OnComponentEndOverlap.AddUniqueDynamic(this, &ASFElevator::OnBoxEndOverlap);
	}
}

/** Event : fait avancer le mouvement de l'ascenseur. */
void ASFElevator::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Move.Direction == 0)
	{
		return;
	}
	const bool bFinished = Move.Advance(DeltaSeconds, MoveLength);
	const float Alpha = MoveCurve.GetRichCurveConst()->Eval(Move.Time);
	SetActorLocation(FMath::Lerp(InitLocation, FVector(0.f, 0.f, 20.f), Alpha));
	if (bFinished && bMechanicArmed)
	{
		bMechanicArmed = false;
		ElevatorMechanic();
	}
}

/** Event : un minerai entre dans l'ascenseur. */
void ASFElevator::OnBoxBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ASFMineralBase* Mineral = Cast<ASFMineralBase>(OtherActor);
	if (!Mineral)
	{
		return;
	}
	UGameplayStatics::PlaySound2D(this, SuccessSound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
	MineralAdded(Mineral);
	GetWorldTimerManager().ClearTimer(MineralTimerHandle);
	TimerComboMaxWithMineral = TimerComboMax / (1.f + TimerComboCoeffDiminution * (CountMineral - 1));
	GetWorldTimerManager().SetTimer(MineralTimerHandle, this, &ASFElevator::ElevatorUp, TimerComboMaxWithMineral, false);
}

/** Event : un minerai sort de l'ascenseur. */
void ASFElevator::OnBoxEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (ASFMineralBase* Mineral = Cast<ASFMineralBase>(OtherActor))
	{
		UGameplayStatics::PlaySound2D(this, FailureSound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
		MineralRemoved(Mineral);
	}
}

/** Event : monte l'ascenseur avec les minerais présents. */
void ASFElevator::ElevatorUp()
{
	UGameplayStatics::PlaySound2D(this, MoveSound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
	TArray<AActor*> Minerals;
	GetOverlappingActors(Minerals, ASFMineralBase::StaticClass());
	for (AActor* Actor : Minerals)
	{
		ASFMineralBase* Mineral = Cast<ASFMineralBase>(Actor);
		if (!Mineral)
		{
			continue;
		}
		if (UStaticMeshComponent* Mesh = Mineral->GetItemMeshComponent())
		{
			Mesh->SetSimulatePhysics(false);
		}
		Mineral->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
		Move.Play();
		bMechanicArmed = true;
	}
}

/** Event : redescend l'ascenseur. */
void ASFElevator::ElevatorDown()
{
	UGameplayStatics::PlaySound2D(this, MoveSound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
	Move.Reverse();
}

/** Vend les minerais et redescend. */
void ASFElevator::ElevatorMechanic()
{
	TArray<TObjectPtr<ASFMineralBase>> ToDestroy = MineralInElevator;
	MineralInElevator.Empty();
	USFGameInstance* Game = Cast<USFGameInstance>(GetGameInstance());
	for (ASFMineralBase* Mineral : ToDestroy)
	{
		if (!IsValid(Mineral))
		{
			continue;
		}
		if (Game)
		{
			Game->MoneyAdd(FMath::TruncToInt(Mineral->Value));
		}
		UGameplayStatics::PlaySound2D(this, MoneySound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
		Mineral->Destroy();
		OnComboFinished.Broadcast();
		ElevatorDown();
	}
	CountMineral = 0;
}

/** Renvoie le temps restant avant le départ de l'ascenseur. */
float ASFElevator::GetComboTimeRemaining() const
{
	return GetWorldTimerManager().GetTimerRemaining(MineralTimerHandle);
}

/** Ajoute un minerai au combo. */
void ASFElevator::MineralAdded(ASFMineralBase* Mineral)
{
	MineralInElevator.Add(Mineral);
	CountMineral = MineralInElevator.Num();
	if (CountMineral == 1)
	{
		OnComboStarted.Broadcast();
	}
	OnComboChanged.Broadcast(CountMineral);
}

/** Retire un minerai du combo. */
void ASFElevator::MineralRemoved(ASFMineralBase* Mineral)
{
	MineralInElevator.RemoveSingle(Mineral);
	CountMineral = MineralInElevator.Num();
	if (CountMineral <= 0)
	{
		OnComboFinished.Broadcast();
	}
	OnComboChanged.Broadcast(CountMineral);
}
