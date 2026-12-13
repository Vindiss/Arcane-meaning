// SpellForge - ascenseur (sf-04).

#include "Elevator/SFElevator.h"
#include "Elevator/SFElevatorStop.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/SFCollision.h"
#include "Core/SFEconomySubsystem.h"
#include "Core/SFEventsSubsystem.h"
#include "Core/SFProgressionSubsystem.h"
#include "Core/SFSellable.h"
#include "Engine/GameInstance.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogSFElevator, Log, All);

ASFElevator::ASFElevator()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	ScoopMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ScoopMesh"));
	ScoopMesh->SetupAttachment(Root);
	ScoopMesh->SetMobility(EComponentMobility::Movable);

	// TODO-DESIGN : dimensions provisoires, à ajuster dans le Blueprint à l'intérieur de la louche.
	CatchVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("CatchVolume"));
	CatchVolume->SetupAttachment(Root);
	CatchVolume->SetBoxExtent(FVector(150.f, 150.f, 75.f));
	CatchVolume->SetRelativeLocation(FVector(0.f, 0.f, 75.f));
	CatchVolume->SetCollisionProfileName(SFCollision::Profile_ElevatorCatch);
}

void ASFElevator::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		SetSubsystems(
			GameInstance->GetSubsystem<USFEconomySubsystem>(),
			GameInstance->GetSubsystem<USFEventsSubsystem>(),
			GameInstance->GetSubsystem<USFProgressionSubsystem>());
	}
	InitializeElevator();
}

void ASFElevator::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AdvanceElevator(DeltaSeconds);
}

void ASFElevator::SetSubsystems(USFEconomySubsystem* InEconomy, USFEventsSubsystem* InEvents, USFProgressionSubsystem* InProgression)
{
	Economy = InEconomy;
	Events = InEvents;
	Progression = InProgression;
}

void ASFElevator::InitializeElevator()
{
	FloorStops.Reset();
	SurfaceStop = nullptr;
	PendingCalls.Reset();
	StateElapsed = 0.f;

	for (TActorIterator<ASFElevatorStop> It(GetWorld()); It; ++It)
	{
		if (!It->bIsSurface)
		{
			FloorStops.Add(*It);
		}
		else if (!SurfaceStop)
		{
			SurfaceStop = *It;
		}
		else
		{
			UE_LOG(LogSFElevator, Warning, TEXT("Plusieurs arrêts de surface : %s est ignoré."), *It->GetName());
		}
	}

	// Position de départ : la surface (appel depuis un étage) ou l'étage le plus profond débloqué.
	if (bStartAtSurface && SurfaceStop)
	{
		CurrentStop = SurfaceStop;
	}
	else
	{
		CurrentStop = FindDeepestUnlockedStop();
	}
	TargetStop = CurrentStop;

	if (!CurrentStop || !SurfaceStop)
	{
		UE_LOG(LogSFElevator, Warning, TEXT("%s : il faut au moins un arrêt d'étage débloqué et un arrêt de surface."), *GetName());
	}
	if (CurrentStop)
	{
		SetActorLocation(CurrentStop->GetActorLocation());
	}

	SetState(ESFElevatorState::Receiving);
}

void ASFElevator::AdvanceElevator(float DeltaSeconds)
{
	switch (State)
	{
	case ESFElevatorState::Receiving:
		// Pause avant de servir un appel mémorisé ; sans appel, l'attente n'a pas de limite.
		if (PendingCalls.Num() > 0)
		{
			StateElapsed += DeltaSeconds;
			if (StateElapsed >= QueuedCallPauseDuration)
			{
				ASFElevatorStop* Next = PendingCalls[0];
				PendingCalls.RemoveAt(0);
				StartTrip(Next);
			}
		}
		break;

	case ESFElevatorState::GoingUp:
	case ESFElevatorState::GoingDown:
	{
		StateElapsed += DeltaSeconds;
		const float Alpha = TripDuration > 0.f ? FMath::Clamp(StateElapsed / TripDuration, 0.f, 1.f) : 1.f;
		SetActorLocation(FMath::InterpEaseInOut(TripStartLocation, TargetStop->GetActorLocation(), Alpha, TravelEaseExponent));
		WakeContents();
		if (Alpha >= 1.f)
		{
			FinishTrip();
		}
		break;
	}

	case ESFElevatorState::Selling:
		StateElapsed += DeltaSeconds;
		if (StateElapsed >= SellingDuration)
		{
			LeaveSurface();
		}
		break;
	}
}

ESFElevatorLeverAction ASFElevator::GetLeverAction(const ASFElevatorStop* Stop) const
{
	if (!Stop || Stop->bIsSurface || !CurrentStop || !SurfaceStop || !Stop->IsUnlocked(Progression))
	{
		return ESFElevatorLeverAction::Unavailable;
	}
	if (State == ESFElevatorState::Receiving && CurrentStop == Stop)
	{
		return ESFElevatorLeverAction::Depart;
	}
	if (PendingCalls.Contains(Stop))
	{
		return ESFElevatorLeverAction::AlreadyQueued;
	}
	if (State == ESFElevatorState::Receiving)
	{
		// Un appel plus ancien en attente passe avant.
		return PendingCalls.IsEmpty() ? ESFElevatorLeverAction::Call : ESFElevatorLeverAction::QueueCall;
	}
	return TargetStop == Stop ? ESFElevatorLeverAction::Arriving : ESFElevatorLeverAction::QueueCall;
}

ESFElevatorLeverAction ASFElevator::UseLever(ASFElevatorStop* Stop)
{
	const ESFElevatorLeverAction Action = GetLeverAction(Stop);
	switch (Action)
	{
	case ESFElevatorLeverAction::Depart:
		StartTrip(SurfaceStop);
		break;
	case ESFElevatorLeverAction::Call:
		StartTrip(Stop);
		break;
	case ESFElevatorLeverAction::QueueCall:
		PendingCalls.Add(Stop);
		break;
	default:
		break;
	}
	return Action;
}

int32 ASFElevator::GetCurrentFloor() const
{
	return CurrentStop ? CurrentStop->GetStopFloor() : ASFElevatorStop::SurfaceFloor;
}

int32 ASFElevator::GetTargetFloor() const
{
	return TargetStop ? TargetStop->GetStopFloor() : ASFElevatorStop::SurfaceFloor;
}

void ASFElevator::StartTrip(ASFElevatorStop* Destination)
{
	TargetStop = Destination;
	TripStartLocation = GetActorLocation();
	StateElapsed = 0.f;

	bool bGoingUp = false;
	if (Destination->bIsSurface)
	{
		TripDuration = GoingUpDuration;
		bGoingUp = true;
	}
	else if (CurrentStop->bIsSurface)
	{
		TripDuration = GoingDownDuration;
	}
	else
	{
		TripDuration = CallTravelDuration;
		bGoingUp = Destination->FloorNumber < CurrentStop->FloorNumber;
	}

	SetState(bGoingUp ? ESFElevatorState::GoingUp : ESFElevatorState::GoingDown);
}

void ASFElevator::FinishTrip()
{
	CurrentStop = TargetStop;
	StateElapsed = 0.f;

	if (CurrentStop->bIsSurface)
	{
		SetState(ESFElevatorState::Selling);
		SellContents();
	}
	else
	{
		PendingCalls.Remove(CurrentStop);
		SetState(ESFElevatorState::Receiving);
	}
}

void ASFElevator::LeaveSurface()
{
	ASFElevatorStop* Next = nullptr;
	if (PendingCalls.Num() > 0)
	{
		Next = PendingCalls[0];
		PendingCalls.RemoveAt(0);
	}
	else
	{
		Next = FindDeepestUnlockedStop();
	}

	if (Next)
	{
		StartTrip(Next);
	}
}

void ASFElevator::SellContents()
{
	if (!Economy)
	{
		UE_LOG(LogSFElevator, Warning, TEXT("%s : aucun porte-monnaie, rien n'est vendu."), *GetName());
		return;
	}

	TArray<UPrimitiveComponent*> Components;
	GetCaughtComponents(Components);

	// Un objet à plusieurs composants n'est vendu qu'une fois.
	TArray<AActor*> Sellables;
	for (const UPrimitiveComponent* Component : Components)
	{
		AActor* Actor = Component->GetOwner();
		if (IsValid(Actor) && Actor->Implements<USFSellable>())
		{
			Sellables.AddUnique(Actor);
		}
	}

	for (AActor* Actor : Sellables)
	{
		const FSFOreInstance Ore = ISFSellable::Execute_GetOreInstance(Actor);
		const int64 Value = Economy->ComputeSellValue(Ore);
		if (Value <= 0)
		{
			UE_LOG(LogSFElevator, Warning, TEXT("%s (%s) vendu pour 0 : vérifier DT_Ores."), *Actor->GetName(), *Ore.OreType.ToString());
		}

		Economy->AddMoney(Value);
		if (Events)
		{
			Events->BroadcastOreSold(Ore, Value);
		}
		OnOreSold.Broadcast(Ore, Value);
		Actor->Destroy();
	}
}

void ASFElevator::GetCaughtComponents(TArray<UPrimitiveComponent*>& OutComponents) const
{
	// Requête directe plutôt que les événements de chevauchement : elle ne dépend pas de GenerateOverlapEvents
	// sur les objets et reflète l'instant exact de l'arrivée.
	FCollisionObjectQueryParams ObjectTypes;
	ObjectTypes.AddObjectTypesToQuery(SFCollision::Channel_Ore);
	ObjectTypes.AddObjectTypesToQuery(SFCollision::Channel_Grabbable);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(SFElevatorCatch), false, this);

	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(
		Overlaps,
		CatchVolume->GetComponentLocation(),
		CatchVolume->GetComponentQuat(),
		ObjectTypes,
		FCollisionShape::MakeBox(CatchVolume->GetScaledBoxExtent()),
		Params);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		if (UPrimitiveComponent* Component = Overlap.GetComponent())
		{
			OutComponents.AddUnique(Component);
		}
	}
}

void ASFElevator::WakeContents()
{
	TArray<UPrimitiveComponent*> Components;
	GetCaughtComponents(Components);
	for (UPrimitiveComponent* Component : Components)
	{
		if (Component->IsSimulatingPhysics())
		{
			Component->WakeAllRigidBodies();
		}
	}
}

void ASFElevator::SetState(ESFElevatorState NewState)
{
	State = NewState;
	if (Events)
	{
		Events->BroadcastElevatorStateChanged(NewState);
	}
	OnElevatorStateChanged.Broadcast(NewState, GetCurrentFloor(), GetTargetFloor());
}

ASFElevatorStop* ASFElevator::FindDeepestUnlockedStop() const
{
	ASFElevatorStop* Deepest = nullptr;
	for (ASFElevatorStop* Stop : FloorStops)
	{
		if (Stop && Stop->IsUnlocked(Progression) && (!Deepest || Stop->FloorNumber > Deepest->FloorNumber))
		{
			Deepest = Stop;
		}
	}
	return Deepest;
}
