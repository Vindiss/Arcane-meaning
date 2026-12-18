#include "SFHoleBarrier.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"

ASFHoleBarrier::ASFHoleBarrier()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

/** Event : reconstruit l'anneau de colliders. */
void ASFHoleBarrier::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	for (UBoxComponent* Piece : Pieces)
	{
		if (Piece)
		{
			Piece->DestroyComponent();
		}
	}
	Pieces.Reset();

	const int32 Count = FMath::Max(Segments, 8);
	const float Step = 2.f * PI / Count;
	// Chaque morceau est un peu plus long que le côté du polygone pour que les joints ne laissent aucun passage.
	const float HalfLength = (Radius + Thickness) * FMath::Tan(Step * 0.5f) + 2.f;
	const float MidRadius = Radius + Thickness * 0.5f;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Angle = Step * Index;
		UBoxComponent* Piece = NewObject<UBoxComponent>(this);
		Piece->CreationMethod = EComponentCreationMethod::UserConstructionScript;
		Piece->SetupAttachment(GetRootComponent());
		Piece->SetBoxExtent(FVector(Thickness * 0.5f, HalfLength, Height * 0.5f));
		Piece->SetRelativeLocation(FVector(FMath::Cos(Angle) * MidRadius, FMath::Sin(Angle) * MidRadius, Height * 0.5f));
		Piece->SetRelativeRotation(FRotator(0.f, FMath::RadiansToDegrees(Angle), 0.f));
		// Seul le joueur (canal Pawn) est arrêté : tout le reste ignore l'anneau.
		Piece->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Piece->SetCollisionObjectType(ECC_WorldStatic);
		Piece->SetCollisionResponseToAllChannels(ECR_Ignore);
		Piece->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		Piece->SetCanEverAffectNavigation(false);
		Piece->SetHiddenInGame(true);
		Piece->ShapeColor = FColor(255, 80, 40);
		Piece->RegisterComponent();
		Pieces.Add(Piece);
	}
}
