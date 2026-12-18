#include "SFElevator.h"
#include "SFComponentUtils.h"
#include "SFGameInstance.h"
#include "SFIngotBase.h"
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
		Link->SetCastShadow(bChainCastShadow);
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
		CountCooledIngots();
		return;
	}
	const bool bFinished = Move.Advance(DeltaSeconds, MoveLength);
	const float Alpha = MoveCurve.GetRichCurveConst()->Eval(Move.Time);
	SetActorLocation(FMath::Lerp(InitLocation, FVector(0.f, 0.f, 20.f), Alpha));
	if (!bFinished)
	{
		return;
	}
	if (bMechanicArmed)
	{
		bMechanicArmed = false;
		ElevatorMechanic();
	}
	else
	{
		ReleaseRiders();
	}
}

/** Event : un minerai ou un lingot entre dans l'ascenseur. */
void ASFElevator::OnBoxBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (ASFIngotBase* Ingot = Cast<ASFIngotBase>(OtherActor))
	{
		// Un lingot chaud n'a pas encore de valeur : il attend d'avoir refroidi.
		if (Ingot->bHot)
		{
			HotIngots.AddUnique(Ingot);
			return;
		}
		ItemAdded(Ingot);
	}
	else if (ASFMineralBase* Mineral = Cast<ASFMineralBase>(OtherActor))
	{
		ItemAdded(Mineral);
	}
}

/** Event : un minerai ou un lingot sort de l'ascenseur. */
void ASFElevator::OnBoxEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	ASFItemBase* Item = Cast<ASFItemBase>(OtherActor);
	// Un minerai a plusieurs composants : il ne sort que quand plus aucun ne touche la zone.
	if (!Item || (!Item->IsActorBeingDestroyed() && OverlappedComp->IsOverlappingActor(Item)))
	{
		return;
	}
	HotIngots.Remove(Cast<ASFIngotBase>(Item));
	if (ItemsInElevator.Contains(Item))
	{
		UGameplayStatics::PlaySound2D(this, FailureSound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
		ItemRemoved(Item);
	}
}

/** Event : monte l'ascenseur avec le chargement présent. */
void ASFElevator::ElevatorUp()
{
	UGameplayStatics::PlaySound2D(this, MoveSound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
	TArray<AActor*> Cargo;
	GetOverlappingActors(Cargo, ASFItemBase::StaticClass());
	bool bSomethingToSell = false;
	for (AActor* Actor : Cargo)
	{
		ASFItemBase* Item = Cast<ASFItemBase>(Actor);
		if (Item && ItemsInElevator.Contains(Item))
		{
			bSomethingToSell = true;
		}
	}
	if (!bSomethingToSell)
	{
		return;
	}
	for (AActor* Actor : Cargo)
	{
		ASFItemBase* Item = Cast<ASFItemBase>(Actor);
		ASFIngotBase* Ingot = Cast<ASFIngotBase>(Actor);
		const bool bRider = Ingot && HotIngots.Contains(Ingot);
		if (!Item || (!bRider && !ItemsInElevator.Contains(Item)))
		{
			continue;
		}
		if (UStaticMeshComponent* Mesh = Item->GetItemMeshComponent())
		{
			Mesh->SetSimulatePhysics(false);
		}
		Item->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
		if (bRider)
		{
			Riders.AddUnique(Ingot);
		}
	}
	Move.Play();
	bMechanicArmed = true;
}

/** Event : redescend l'ascenseur. */
void ASFElevator::ElevatorDown()
{
	UGameplayStatics::PlaySound2D(this, MoveSound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
	Move.Reverse();
}

/** Vend le chargement et redescend. */
void ASFElevator::ElevatorMechanic()
{
	TArray<TObjectPtr<ASFItemBase>> ToSell = ItemsInElevator;
	ItemsInElevator.Empty();
	USFGameInstance* Game = Cast<USFGameInstance>(GetGameInstance());
	for (ASFItemBase* Item : ToSell)
	{
		if (!IsValid(Item))
		{
			continue;
		}
		if (Game)
		{
			if (const ASFMineralBase* Mineral = Cast<ASFMineralBase>(Item))
			{
				Game->MoneyAdd(FMath::TruncToInt(Mineral->Value));
			}
			else if (const ASFIngotBase* Ingot = Cast<ASFIngotBase>(Item))
			{
				Game->MoneyAdd(FMath::RoundToInt(Ingot->FinalVal));
			}
		}
		UGameplayStatics::PlaySound2D(this, MoneySound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
		Item->Destroy();
	}
	CountMineral = 0;
	OnComboFinished.Broadcast();
	ElevatorDown();
}

/** Compte les lingots qui ont refroidi dans l'ascenseur. */
void ASFElevator::CountCooledIngots()
{
	for (int32 Index = HotIngots.Num() - 1; Index >= 0; --Index)
	{
		ASFIngotBase* Ingot = HotIngots[Index].Get();
		if (!Ingot || !Ingot->bHot)
		{
			HotIngots.RemoveAt(Index);
			if (Ingot)
			{
				ItemAdded(Ingot);
			}
		}
	}
}

/** Rend leur physique aux lingots chauds qui ont fait l'aller-retour. */
void ASFElevator::ReleaseRiders()
{
	for (const TWeakObjectPtr<ASFIngotBase>& Rider : Riders)
	{
		if (ASFIngotBase* Ingot = Rider.Get())
		{
			Ingot->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
			if (UStaticMeshComponent* Mesh = Ingot->GetItemMeshComponent())
			{
				Mesh->SetSimulatePhysics(true);
				// Sans cela, le corps garde la vitesse de la descente et traverse le wagonnet.
				Mesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
				Mesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
			}
		}
	}
	Riders.Empty();
}

/** Renvoie le temps restant avant le départ de l'ascenseur. */
float ASFElevator::GetComboTimeRemaining() const
{
	return GetWorldTimerManager().GetTimerRemaining(MineralTimerHandle);
}

/** Ajoute un minerai ou un lingot refroidi au combo et relance le minuteur. */
void ASFElevator::ItemAdded(ASFItemBase* Item)
{
	if (ItemsInElevator.Contains(Item))
	{
		return;
	}
	ItemsInElevator.Add(Item);
	CountMineral = ItemsInElevator.Num();
	UGameplayStatics::PlaySound2D(this, SuccessSound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
	if (CountMineral == 1)
	{
		OnComboStarted.Broadcast();
	}
	OnComboChanged.Broadcast(CountMineral);
	TimerComboMaxWithMineral = TimerComboMax / (1.f + TimerComboCoeffDiminution * (CountMineral - 1));
	GetWorldTimerManager().SetTimer(MineralTimerHandle, this, &ASFElevator::ElevatorUp, TimerComboMaxWithMineral, false);
}

/** Retire un objet du combo. */
void ASFElevator::ItemRemoved(ASFItemBase* Item)
{
	ItemsInElevator.RemoveSingle(Item);
	CountMineral = ItemsInElevator.Num();
	if (CountMineral <= 0)
	{
		OnComboFinished.Broadcast();
	}
	OnComboChanged.Broadcast(CountMineral);
}
