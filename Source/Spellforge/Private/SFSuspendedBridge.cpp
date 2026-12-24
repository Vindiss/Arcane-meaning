#include "SFSuspendedBridge.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

/** Crée les trois composants d'instances (planches, cordes, poteaux) et les meshes par défaut. */
ASFSuspendedBridge::ASFSuspendedBridge()
{
	PrimaryActorTick.bCanEverTick = false;
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Planks = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Planks"));
	Ropes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Ropes"));
	Posts = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Posts"));
	Planks->SetupAttachment(Root);
	Ropes->SetupAttachment(Root);
	Posts->SetupAttachment(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	PlankMesh = Cube.Object;
	RopeMesh = Cube.Object;
	PostMesh = Cube.Object;
}

/** Ajoute une instance d'un mesh étiré à la taille demandée (cm), centrée sur Center. */
void ASFSuspendedBridge::AddSized(UInstancedStaticMeshComponent* Component, const FVector& Center, const FQuat& Rotation, const FVector& Size)
{
	const UStaticMesh* Mesh = Component->GetStaticMesh();
	if (!Mesh)
	{
		return;
	}
	const FBox Box = Mesh->GetBoundingBox();
	const FVector Base = Box.GetSize().ComponentMax(FVector(1.f));
	const FVector Scale = Size / Base;
	const FVector Location = Center - Rotation.RotateVector(Box.GetCenter() * Scale);
	Component->AddInstance(FTransform(Rotation, Location, Scale), true);
}

/** Point du tablier à la fraction Alpha (0..1), affaissement compris. */
FVector ASFSuspendedBridge::PointAt(float Alpha) const
{
	FVector Point = FMath::Lerp(StartPoint, EndPoint, Alpha);
	Point.Z -= SagRatio * FVector::Dist(StartPoint, EndPoint) * 4.f * Alpha * (1.f - Alpha);
	return Point;
}

/** Construit (ou reconstruit) le pont entre deux points ; bCollision faux pour un aperçu. */
void ASFSuspendedBridge::Build(const FVector& Start, const FVector& End, bool bCollision)
{
	StartPoint = Start;
	EndPoint = End;
	SetActorLocation(Start);

	Planks->SetStaticMesh(PlankMesh);
	Ropes->SetStaticMesh(RopeMesh);
	Posts->SetStaticMesh(PostMesh);
	for (UInstancedStaticMeshComponent* Component : { Planks.Get(), Ropes.Get(), Posts.Get() })
	{
		Component->ClearInstances();
		Component->SetCollisionProfileName(bCollision ? TEXT("BlockAll") : TEXT("NoCollision"));
	}

	const float Length = FVector::Dist(Start, End);
	const FVector Flat = (End - Start).GetSafeNormal2D();
	const FVector Side(-Flat.Y, Flat.X, 0.f);

	// Planches : chacune suit la pente locale de la courbe, avec un léger recouvrement.
	const int32 Count = FMath::Max(1, FMath::CeilToInt(Length / PlankLength));
	for (int32 i = 0; i < Count; ++i)
	{
		const FVector A = PointAt(static_cast<float>(i) / Count);
		const FVector B = PointAt(static_cast<float>(i + 1) / Count);
		const FQuat Rotation = FRotationMatrix::MakeFromXY((B - A).GetSafeNormal(), Side).ToQuat();
		AddSized(Planks, (A + B) * 0.5f, Rotation, FVector(FVector::Dist(A, B) * 0.96f, Width, PlankThickness));
	}

	// Cordes garde-corps et suspentes, de chaque côté.
	const int32 Segments = FMath::Max(2, FMath::CeilToInt(Length / 120.f));
	for (const float Sign : { -1.f, 1.f })
	{
		const FVector Offset = Side * Sign * (Width * 0.5f + 4.f);
		const FVector Up(0.f, 0.f, RailHeight);
		for (int32 i = 0; i < Segments; ++i)
		{
			const FVector A = PointAt(static_cast<float>(i) / Segments) + Offset;
			const FVector B = PointAt(static_cast<float>(i + 1) / Segments) + Offset;
			const FQuat Rotation = FRotationMatrix::MakeFromX((B - A).GetSafeNormal()).ToQuat();
			AddSized(Ropes, (A + B) * 0.5f + Up, Rotation, FVector(FVector::Dist(A, B) + 2.f, 6.f, 6.f));
			if (i > 0)
			{
				AddSized(Ropes, A + Up * 0.5f, FQuat::Identity, FVector(4.f, 4.f, RailHeight));
			}
		}
		// Poteaux d'ancrage aux deux rives.
		for (const FVector& End2 : { StartPoint, EndPoint })
		{
			AddSized(Posts, End2 + Offset + FVector(0.f, 0.f, RailHeight * 0.55f), Flat.ToOrientationQuat(), FVector(18.f, 18.f, RailHeight * 1.1f));
		}
	}
}

/** Joue le son et prévient le Blueprint que le pont est définitivement posé. */
void ASFSuspendedBridge::NotifyBuilt()
{
	if (BuildSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, BuildSound, (StartPoint + EndPoint) * 0.5f);
	}
	OnBuilt(StartPoint, EndPoint);
}
