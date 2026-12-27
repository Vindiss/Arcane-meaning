#include "SFSuspendedBridge.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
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

/** Ajoute une instance d'un mesh modélisé à taille réelle, placé sur son pivot. */
void ASFSuspendedBridge::AddPlaced(UInstancedStaticMeshComponent* Component, const FVector& Location, const FQuat& Rotation, const FVector& Scale)
{
	if (Component && Component->GetStaticMesh())
	{
		Component->AddInstance(FTransform(Rotation, Location, Scale), true);
	}
}

/** Renvoie le composant d'instances facultatif, créé au premier besoin, vidé et réglé. */
UInstancedStaticMeshComponent* ASFSuspendedBridge::PrepareExtra(TObjectPtr<UInstancedStaticMeshComponent>& Slot, UStaticMesh* Mesh, bool bCollision)
{
	if (!Mesh)
	{
		if (Slot)
		{
			Slot->ClearInstances();
		}
		return nullptr;
	}
	if (!Slot)
	{
		Slot = NewObject<UInstancedStaticMeshComponent>(this);
		Slot->SetupAttachment(GetRootComponent());
		Slot->RegisterComponent();
	}
	Slot->SetStaticMesh(Mesh);
	Slot->ClearInstances();
	Slot->SetCollisionProfileName(bCollision ? TEXT("BlockAll") : TEXT("NoCollision"));
	return Slot;
}

/** Crée une lumière de poteau sans ombre, aux réglages du Blueprint. */
void ASFSuspendedBridge::AddPostLight(const FVector& Location)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->SetupAttachment(GetRootComponent());
	Light->RegisterComponent();
	Light->SetWorldLocation(Location);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(PostLightIntensity);
	Light->SetLightColor(PostLightColor);
	Light->SetAttenuationRadius(PostLightRadius);
	Light->SetCastShadows(false);
	PostLights.Add(Light);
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

	UInstancedStaticMeshComponent* AltPlanks = PrepareExtra(PlanksAlt, bAuthoredMeshes ? PlankMeshAlt.Get() : nullptr, bCollision);
	UInstancedStaticMeshComponent* AltPosts = PrepareExtra(PostsAlt, bAuthoredMeshes ? PostMeshAlt.Get() : nullptr, bCollision);
	UInstancedStaticMeshComponent* HangerParts = PrepareExtra(Hangers, bAuthoredMeshes ? HangerMesh.Get() : nullptr, bCollision);
	for (UPointLightComponent* Light : PostLights)
	{
		if (Light)
		{
			Light->DestroyComponent();
		}
	}
	PostLights.Reset();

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
		if (bAuthoredMeshes)
		{
			UInstancedStaticMeshComponent* Target = AltPlanks && i % AltPlankEvery == AltPlankEvery - 1 ? AltPlanks : Planks.Get();
			AddPlaced(Target, (A + B) * 0.5f, Rotation, FVector(FVector::Dist(A, B) / PlankLength, 1.f, 1.f));
		}
		else
		{
			AddSized(Planks, (A + B) * 0.5f, Rotation, FVector(FVector::Dist(A, B) * 0.96f, Width, PlankThickness));
		}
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
			if (bAuthoredMeshes && Ropes->GetStaticMesh())
			{
				const float Native = FMath::Max(Ropes->GetStaticMesh()->GetBoundingBox().GetSize().X, 1.0);
				AddPlaced(Ropes, (A + B) * 0.5f + Up, Rotation, FVector((FVector::Dist(A, B) + 2.f) / Native, 1.f, 1.f));
			}
			else
			{
				AddSized(Ropes, (A + B) * 0.5f + Up, Rotation, FVector(FVector::Dist(A, B) + 2.f, 6.f, 6.f));
			}
			if (i > 0)
			{
				if (HangerParts)
				{
					AddPlaced(HangerParts, A, Flat.ToOrientationQuat(), FVector::OneVector);
				}
				else
				{
					AddSized(Ropes, A + Up * 0.5f, FQuat::Identity, FVector(4.f, 4.f, RailHeight));
				}
			}
		}
		// Poteaux d'ancrage aux deux rives (ceux de la rive d'arrivée sont retournés d'un demi-tour).
		for (int32 k = 0; k < 2; ++k)
		{
			const FVector Foot = (k == 0 ? StartPoint : EndPoint) + Offset;
			if (!bAuthoredMeshes)
			{
				AddSized(Posts, Foot + FVector(0.f, 0.f, RailHeight * 0.55f), Flat.ToOrientationQuat(), FVector(18.f, 18.f, RailHeight * 1.1f));
				continue;
			}
			const FQuat Rotation = (k == 0 ? Flat : -Flat).ToOrientationQuat();
			// La variante occupe une diagonale : côté extérieur sur les deux rives.
			const bool bAlt = AltPosts && ((k == 0) == (Sign < 0.f));
			AddPlaced(bAlt ? AltPosts : Posts.Get(), Foot, Rotation, FVector::OneVector);
			if (bCollision && PostLightIntensity > 0.f && (bAlt || !AltPosts))
			{
				AddPostLight(Foot + Rotation.RotateVector(PostLightOffset));
			}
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
