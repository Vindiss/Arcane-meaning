#include "SFShaftHopper.h"
#include "SFComponentUtils.h"
#include "SFElevator.h"
#include "SFItemBase.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

ASFShaftHopper::ASFShaftHopper()
{
	PrimaryActorTick.bCanEverTick = true;
}

/** Event : retrouve la trappe. */
void ASFShaftHopper::BeginPlay()
{
	Super::BeginPlay();
	Gate = SFFindComponent<UPrimitiveComponent>(this, TEXT("GateMesh"));
	if (Gate)
	{
		ClosedLocation = Gate->GetRelativeLocation();
	}
}

/** Event : ouvre ou ferme la trappe. */
void ASFShaftHopper::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Gate)
	{
		return;
	}
	const bool bOpen = Elevator && Elevator->IsStoppedAt(DockHeight) && Elevator->GetLoadCount() < ElevatorCapacity;
	if (bOpen != bWasOpen)
	{
		bWasOpen = bOpen;
		UGameplayStatics::PlaySoundAtLocation(this, GateSound, GetActorLocation(), FRotator::ZeroRotator, 0.7f, 1.f, 0.f,
			SoundAttenuation);
		if (bOpen)
		{
			WakeContents();
		}
	}
	const float Target = bOpen ? 1.f : 0.f;
	if (Opening != Target)
	{
		Opening = FMath::FInterpConstantTo(Opening, Target, DeltaSeconds, 1.f / GateTime);
		Gate->SetRelativeLocation(ClosedLocation + OpenOffset * Opening);
	}
}

/** Réveille les minerais retenus. */
void ASFShaftHopper::WakeContents() const
{
	FVector Origin;
	FVector Extent;
	GetActorBounds(true, Origin, Extent);
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity,
		FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllDynamicObjects), FCollisionShape::MakeBox(Extent + FVector(50.f)));
	for (const FOverlapResult& Overlap : Overlaps)
	{
		UPrimitiveComponent* Component = Overlap.GetComponent();
		if (Component && Component->IsSimulatingPhysics() && Cast<ASFItemBase>(Component->GetOwner()))
		{
			Component->WakeRigidBody();
		}
	}
}
