#include "SFMagicHeart.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

ASFMagicHeart::ASFMagicHeart()
{
	PrimaryActorTick.bCanEverTick = true;
	bEndless = true;
	TotalHP = 100.f;
	GeodeEveryHP = 10.f;
	PurityCore = 9;
	PurityJitter = 1;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Floater = CreateDefaultSubobject<USceneComponent>(TEXT("Floater"));
	Floater->SetupAttachment(RootComponent);
	// Ces deux noms sont ceux que cherche le gisement.
	Core = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Core->SetupAttachment(Floater);
	Core->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Core->SetCanEverAffectNavigation(false);
	// La lumière est au centre du cristal : son ombre plongerait la cavité dans le noir.
	Core->SetCastShadow(false);
	USceneComponent* Spawn = CreateDefaultSubobject<USceneComponent>(TEXT("GeodeSpawn"));
	Spawn->SetupAttachment(RootComponent);
	Spawn->SetRelativeLocation(FVector(0.f, 0.f, -185.f));

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("HeartGlow"));
	Light->SetupAttachment(RootComponent);
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetAttenuationRadius(950.f);
	Light->SetSourceRadius(60.f);
	Light->SetIntensity(LightIntensity);
	Hum = CreateDefaultSubobject<UAudioComponent>(TEXT("Hum"));
	Hum->SetupAttachment(RootComponent);
	Threads = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Threads"));
	Threads->SetupAttachment(RootComponent);
	Threads->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Threads->SetCastShadow(false);
}

/** Event : choisit le modèle. */
void ASFMagicHeart::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	FRandomStream Random(LookSeed);
	if (CoreMeshes.Num() > 0)
	{
		Core->SetStaticMesh(CoreMeshes[Random.RandRange(0, CoreMeshes.Num() - 1)]);
	}
	const FQuat Turn(Random.VRand(), Random.FRandRange(0.f, UE_TWO_PI));
	Core->SetRelativeRotation(Turn);
	if (CrystalMaterial)
	{
		Core->SetMaterial(0, CrystalMaterial);
	}
}

/** Event : crée les éclats et les matériaux animés. */
void ASFMagicHeart::BeginPlay()
{
	Super::BeginPlay();
	FRandomStream Random(LookSeed * 31 + 7);
	Time = Random.FRandRange(0.f, 20.f);
	UMaterialInstanceDynamic* Crystal = CrystalMaterial ? Core->CreateDynamicMaterialInstance(0, CrystalMaterial) : nullptr;
	if (Crystal)
	{
		Pulsing.Add(Crystal);
	}
	for (int32 Index = 0; Index < ShardCount && ShardMeshes.Num() > 0; ++Index)
	{
		UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(this);
		Mesh->SetStaticMesh(ShardMeshes[Index % ShardMeshes.Num()]);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCastShadow(false);
		Mesh->SetupAttachment(Floater);
		Mesh->RegisterComponent();
		if (Crystal)
		{
			Mesh->SetMaterial(0, Crystal);
		}
		FSFHeartShard& Shard = Shards.AddDefaulted_GetRef();
		Shard.Mesh = Mesh;
		// Orbites peu inclinées, réparties autour du cristal : un anneau brouillon plutôt qu'un nuage.
		Shard.Orbit = FRotator(Random.FRandRange(-38.f, 38.f), Random.FRandRange(0.f, 360.f), Random.FRandRange(-38.f, 38.f)).Quaternion();
		Shard.SpinAxis = Random.VRand();
		Shard.Radius = Random.FRandRange(OrbitRadius.X, OrbitRadius.Y);
		Shard.Speed = Random.FRandRange(9.f, 22.f);
		Shard.Phase = Index * 360.f / ShardCount + Random.FRandRange(-15.f, 15.f);
	}
}

/** Tisse les fils de lumière le long de ces chemins (monde), du cœur vers les filons. */
void ASFMagicHeart::SetThreads(const TArray<TArray<FVector>>& Paths)
{
	constexpr int32 Sides = 5;
	constexpr int32 Strands = 3;
	TArray<FVector> Vertices;
	TArray<int32> Triangles;
	TArray<FVector> Normals;
	TArray<FVector2D> UVs;
	TArray<FColor> Colors;
	FRandomStream Random(LookSeed * 17 + 3);
	for (const TArray<FVector>& Rough : Paths)
	{
		if (Rough.Num() < 3)
		{
			continue;
		}
		// Points intermédiaires sur une courbe douce : le fil ne montre aucun angle.
		constexpr int32 Smooth = 3;
		TArray<FVector> Path;
		for (int32 Index = 0; Index < Rough.Num() - 1; ++Index)
		{
			const FVector& Before = Rough[FMath::Max(Index - 1, 0)];
			const FVector& After = Rough[FMath::Min(Index + 2, Rough.Num() - 1)];
			for (int32 Part = 0; Part < Smooth; ++Part)
			{
				Path.Add(FMath::CubicInterp(Rough[Index], (Rough[Index + 1] - Before) * 0.5f, Rough[Index + 1],
					(After - Rough[Index]) * 0.5f, static_cast<float>(Part) / Smooth));
			}
		}
		Path.Add(Rough.Last());
		const FVector Along = (Path.Last() - Path[0]).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		FVector Side;
		FVector Up;
		Along.FindBestAxisVectors(Side, Up);
		for (int32 Strand = 0; Strand < Strands; ++Strand)
		{
			// Chaque brin s'enroule autour du chemin et rejoint les autres à l'entrée du filon.
			const float Turn = Strand * UE_TWO_PI / Strands + Random.FRandRange(-0.4f, 0.4f);
			const float Twist = Random.FRandRange(0.7f, 1.3f) * (Random.FRand() < 0.5f ? -1.f : 1.f);
			const float Width = Random.FRandRange(0.3f, 0.8f);
			const int32 First = Vertices.Num();
			float Length = 0.f;
			for (int32 Step = 0; Step < Path.Num(); ++Step)
			{
				const float Alpha = static_cast<float>(Step) / (Path.Num() - 1);
				Length += Step > 0 ? (Path[Step] - Path[Step - 1]).Size() : 0.f;
				const float Loose = 24.f * FMath::Sin(FMath::Min(Alpha * 1.6f, 1.f) * UE_PI) + 4.f;
				const float Wind = Turn + Alpha * Twist * 9.f;
				const FVector Middle = Path[Step] + (Side * FMath::Cos(Wind) + Up * FMath::Sin(Wind)) * Loose;
				for (int32 Corner = 0; Corner <= Sides; ++Corner)
				{
					const float Around = Corner * UE_TWO_PI / Sides;
					const FVector Out = Side * FMath::Cos(Around) + Up * FMath::Sin(Around);
					Vertices.Add(GetActorTransform().InverseTransformPosition(Middle + Out * Width * (1.f - Alpha * 0.5f)));
					Normals.Add(GetActorTransform().InverseTransformVectorNoScale(Out));
					UVs.Add(FVector2D(Length / 100.f, static_cast<float>(Corner) / Sides));
					// Rouge : le fil s'éteint au bout.
					Colors.Add(FColor(static_cast<uint8>(255.f * FMath::Clamp((1.f - Alpha) * 4.f, 0.f, 1.f)), 0, 0, 255));
				}
				for (int32 Corner = 0; Step > 0 && Corner < Sides; ++Corner)
				{
					const int32 A = First + (Step - 1) * (Sides + 1) + Corner;
					const int32 B = A + Sides + 1;
					Triangles.Append({ A, B, A + 1, A + 1, B, B + 1 });
				}
			}
		}
	}
	Threads->ClearAllMeshSections();
	if (Vertices.Num() == 0)
	{
		return;
	}
	Threads->CreateMeshSection(0, Vertices, Triangles, Normals, UVs, Colors, TArray<FProcMeshTangent>(), false);
	if (ThreadMaterial)
	{
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(ThreadMaterial, this);
		Threads->SetMaterial(0, Material);
		Pulsing.Add(Material);
	}
}

/** Force du battement à cet instant (0 à 1) : deux coups rapprochés, puis un repos. */
float ASFMagicHeart::GetBeat() const
{
	const float Moment = FMath::Fmod(Time, BeatPeriod);
	const auto Knock = [Moment](float At, float Width)
	{
		return FMath::Exp(-FMath::Square((Moment - At) / Width));
	};
	return FMath::Min(Knock(0.3f, 0.12f) + 0.6f * Knock(0.68f, 0.16f), 1.f);
}

/** Event : flottement, battements et orbites. */
void ASFMagicHeart::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Time += DeltaSeconds;
	Excitement = FMath::FInterpTo(Excitement, 0.f, DeltaSeconds, 2.5f);

	const float Pulse = FMath::Min(GetBeat() + Excitement, 1.5f);
	Light->SetIntensity(LightIntensity * (0.75f + 0.6f * Pulse));
	// Loin des yeux, seule la lumière continue de battre.
	if (!Core->WasRecentlyRendered(0.5f) && !Threads->WasRecentlyRendered(0.5f))
	{
		return;
	}
	for (UMaterialInstanceDynamic* Material : Pulsing)
	{
		Material->SetScalarParameterValue(TEXT("Pulse"), Pulse);
	}
	Floater->SetRelativeLocation(FVector(0.f, 0.f, FloatHeight * FMath::Sin(Time * 0.8f)));
	Core->SetRelativeScale3D(FVector(1.f + 0.012f * Pulse));
	for (const FSFHeartShard& Shard : Shards)
	{
		// Un coup de pioche écarte les éclats, qui reviennent ensuite.
		const float Radius = Shard.Radius * (1.f + 0.02f * Pulse) + 35.f * Excitement;
		const float Angle = FMath::DegreesToRadians(Shard.Phase + Shard.Speed * Time);
		const FVector Place = Shard.Orbit.RotateVector(FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * Radius);
		Shard.Mesh->SetRelativeLocationAndRotation(Place, FQuat(Shard.SpinAxis, Time * 0.6f + Shard.Phase));
	}
}

/** Event : le cœur réagit quand on le mine. */
float ASFMagicHeart::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator,
	AActor* DamageCauser)
{
	const float Actual = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (Actual > 0.f)
	{
		Excitement = 1.f;
	}
	return Actual;
}
