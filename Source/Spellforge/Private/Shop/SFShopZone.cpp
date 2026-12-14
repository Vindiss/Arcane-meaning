// SpellForge - boutique (sf-05) : base des zones.

#include "Shop/SFShopZone.h"
#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/SFCollision.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"

ASFShopZone::ASFShopZone()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;

	Volume = CreateDefaultSubobject<UBoxComponent>(TEXT("Volume"));
	SetRootComponent(Volume);
	Volume->SetBoxExtent(FVector(75.f, 75.f, 50.f));
	Volume->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	Volume->SetHiddenInGame(false);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Label"));
	Label->SetupAttachment(Volume);
	Label->SetRelativeLocation(FVector(0.f, 0.f, 90.f));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(18.f);
}

void ASFShopZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	ProcessZone();
}

TArray<AActor*> ASFShopZone::FindActorsInZone() const
{
	TArray<AActor*> Actors;
	const UWorld* World = GetWorld();
	if (!World)
	{
		return Actors;
	}

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(SFCollision::Channel_Grabbable);
	ObjectParams.AddObjectTypesToQuery(SFCollision::Channel_Ore);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Volume->GetComponentLocation(), Volume->GetComponentQuat(), ObjectParams,
		FCollisionShape::MakeBox(Volume->GetScaledBoxExtent()), FCollisionQueryParams(SCENE_QUERY_STAT(SFShopZone), false, this));

	for (const FOverlapResult& Overlap : Overlaps)
	{
		if (AActor* Actor = Overlap.GetActor())
		{
			Actors.AddUnique(Actor);
		}
	}
	return Actors;
}
