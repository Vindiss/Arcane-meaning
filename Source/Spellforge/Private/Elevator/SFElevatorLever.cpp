// SpellForge - ascenseur (sf-04) : levier d'étage.

#include "Elevator/SFElevatorLever.h"
#include "Elevator/SFElevator.h"
#include "Elevator/SFElevatorStop.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

#define LOCTEXT_NAMESPACE "SFElevatorLever"

ASFElevatorLever::ASFElevatorLever()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	BaseMesh->SetupAttachment(RootComponent);

	HandlePivot = CreateDefaultSubobject<USceneComponent>(TEXT("HandlePivot"));
	HandlePivot->SetupAttachment(RootComponent);

	HandleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HandleMesh"));
	HandleMesh->SetupAttachment(HandlePivot);

	DepartText = LOCTEXT("Depart", "Envoyer l'ascenseur à la surface");
	CallText = LOCTEXT("Call", "Appeler l'ascenseur");
	QueueCallText = LOCTEXT("QueueCall", "Appeler l'ascenseur (il viendra après son trajet)");
	ArrivingText = LOCTEXT("Arriving", "L'ascenseur arrive");
	AlreadyQueuedText = LOCTEXT("AlreadyQueued", "Appel déjà enregistré");
	UnavailableText = LOCTEXT("Unavailable", "Ce levier ne répond pas");
}

void ASFElevatorLever::BeginPlay()
{
	Super::BeginPlay();

	if (!Elevator)
	{
		TActorIterator<ASFElevator> It(GetWorld());
		if (It)
		{
			Elevator = *It;
		}
	}
}

void ASFElevatorLever::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AdvanceLever(DeltaSeconds);
}

void ASFElevatorLever::Interact_Implementation(AActor* InteractingActor)
{
	if (bAnimating)
	{
		return;
	}

	bAnimating = true;
	SwingElapsed = 0.f;
	RestRotation = HandlePivot->GetRelativeRotation().Quaternion();
	SetActorTickEnabled(true);
	OnLeverPulled();
}

FText ASFElevatorLever::GetInteractionText_Implementation() const
{
	const ESFElevatorLeverAction Action = Elevator ? Elevator->GetLeverAction(Stop) : ESFElevatorLeverAction::Unavailable;
	switch (Action)
	{
	case ESFElevatorLeverAction::Depart:
		return DepartText;
	case ESFElevatorLeverAction::Call:
		return CallText;
	case ESFElevatorLeverAction::QueueCall:
		return QueueCallText;
	case ESFElevatorLeverAction::Arriving:
		return ArrivingText;
	case ESFElevatorLeverAction::AlreadyQueued:
		return AlreadyQueuedText;
	default:
		return UnavailableText;
	}
}

bool ASFElevatorLever::CanInteract_Implementation(AActor* InteractingActor) const
{
	return !bAnimating;
}

void ASFElevatorLever::AdvanceLever(float DeltaSeconds)
{
	if (!bAnimating)
	{
		return;
	}

	SwingElapsed += DeltaSeconds;
	const float Alpha = SwingDuration > 0.f ? FMath::Clamp(SwingElapsed / SwingDuration, 0.f, 1.f) : 1.f;

	// Demi-sinusoïde : 0 → SwingAngle → 0.
	const float Angle = SwingAngle * FMath::Sin(Alpha * UE_PI);
	HandlePivot->SetRelativeRotation(RestRotation * FRotator(Angle, 0.f, 0.f).Quaternion());

	if (Alpha >= 1.f)
	{
		HandlePivot->SetRelativeRotation(RestRotation);
		bAnimating = false;
		SetActorTickEnabled(false);

		// La situation a pu changer pendant l'animation : elle est évaluée maintenant.
		const ESFElevatorLeverAction Action = Elevator ? Elevator->UseLever(Stop) : ESFElevatorLeverAction::Unavailable;
		OnLeverResolved(Action);
	}
}

#undef LOCTEXT_NAMESPACE
