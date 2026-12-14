// SpellForge - Pierre de vent (sf-06).

#include "Machines/SFWindStone.h"

#include "Components/ArrowComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/SFCollision.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"

namespace
{
	/**
	 * Types d'objets concernés par le vent.
	 * @param bWithStatic  true pour inclure le décor (recherche d'obstacles).
	 * @return Paramètres de requête, sans les pions.
	 */
	FCollisionObjectQueryParams MakeWindQuery(bool bWithStatic)
	{
		FCollisionObjectQueryParams Query;
		Query.AddObjectTypesToQuery(ECC_WorldDynamic);
		Query.AddObjectTypesToQuery(ECC_PhysicsBody);
		Query.AddObjectTypesToQuery(SFCollision::Channel_Grabbable);
		Query.AddObjectTypesToQuery(SFCollision::Channel_Ore);
		if (bWithStatic)
		{
			Query.AddObjectTypesToQuery(ECC_WorldStatic);
		}
		return Query;
	}
}

ASFWindStone::ASFWindStone()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	WindOrigin = CreateDefaultSubobject<UArrowComponent>(TEXT("WindOrigin"));
	WindOrigin->SetupAttachment(GetMesh());

	// Cube de 50 cm tant qu'un Blueprint n'a pas mis son mesh.
	GetMesh()->SetRelativeScale3D(FVector(0.5f));
}

void ASFWindStone::BeginPlay()
{
	Super::BeginPlay();
	bActivated = bStartsActivated;
	RefreshBlowing();
}

void ASFWindStone::ToggleActivation()
{
	bActivated = !bActivated;
	RefreshBlowing();
}

void ASFWindStone::OnHeldStateChanged()
{
	RefreshBlowing();
}

void ASFWindStone::RefreshBlowing()
{
	const bool bBlowing = IsBlowing();
	SetActorTickEnabled(bBlowing);
	if (bBlowing != bWasBlowing)
	{
		bWasBlowing = bBlowing;
		OnWindChanged.Broadcast(bBlowing);
	}
}

bool ASFWindStone::IsInCone(const FVector& Origin, const FVector& Direction, const FVector& Point, float Length, float ConeHalfAngle)
{
	const FVector Offset = Point - Origin;
	const float Distance = Offset.Size();
	return Distance > UE_KINDA_SMALL_NUMBER && Distance <= Length
		&& FVector::DotProduct(Offset / Distance, Direction) >= FMath::Cos(FMath::DegreesToRadians(ConeHalfAngle));
}

void ASFWindStone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!IsBlowing())
	{
		return;
	}

	const FVector Origin = WindOrigin->GetComponentLocation();
	const FVector Direction = WindOrigin->GetForwardVector();

	TArray<FOverlapResult> Overlaps;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(SFWindOverlap), false, this);
	GetWorld()->OverlapMultiByObjectType(
		Overlaps, Origin, FQuat::Identity, MakeWindQuery(false), FCollisionShape::MakeSphere(Range), Params);

	TSet<UPrimitiveComponent*> Pushed;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		UPrimitiveComponent* Body = Overlap.GetComponent();
		if (!Body || Pushed.Contains(Body) || !Body->IsSimulatingPhysics())
		{
			continue;
		}
		Pushed.Add(Body);

		const ASFBuildable* Buildable = Cast<ASFBuildable>(Body->GetOwner());
		if (Buildable && (Buildable->BlocksWind() || Buildable->IsHeld()))
		{
			continue;
		}

		const FVector Point = Body->GetCenterOfMass();
		if (!IsInCone(Origin, Direction, Point, Range, HalfAngle) || !IsReachedByWind(Origin, *Body))
		{
			continue;
		}
		const float Falloff = FMath::Lerp(1.f, StrengthAtMaxRange, FVector::Dist(Origin, Point) / Range);
		Body->AddForce(Direction * Strength * Falloff, NAME_None, bIgnoreMass);
	}
}

bool ASFWindStone::IsReachedByWind(const FVector& Start, const UPrimitiveComponent& Target) const
{
	TArray<FHitResult> Hits;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(SFWindTrace), false, this);
	GetWorld()->LineTraceMultiByObjectType(Hits, Start, Target.GetCenterOfMass(), MakeWindQuery(true), Params);

	for (const FHitResult& Hit : Hits)
	{
		const UPrimitiveComponent* Obstacle = Hit.GetComponent();
		// Les zones de détection ne sont pas des obstacles.
		if (!Obstacle || Obstacle == &Target || Obstacle->GetCollisionResponseToChannel(SFCollision::Channel_Ore) != ECR_Block)
		{
			continue;
		}
		// Un objet libre se laisse traverser ; un décor, un objet figé ou une plaque arrête le souffle.
		const ASFBuildable* Buildable = Cast<ASFBuildable>(Hit.GetActor());
		if (!Obstacle->IsSimulatingPhysics() || (Buildable && Buildable->BlocksWind()))
		{
			return false;
		}
	}
	return true;
}
