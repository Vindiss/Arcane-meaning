#include "SFVeinVolume.h"
#include "SFSoundVariants.h"
#include "SFDepositDebris.h"
#include "SFDepositV2.h"
#include "SFMineralBase.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace
{
	/** Minerais créés au plus par un seul trou ; le reste tombe au trou suivant. */
	constexpr int32 GMaxOrePerHole = 24;

	/** Bruit doux entre -1 et 1 ; Size est la taille des bosses (cm). */
	float Lumps(const FVector& Point, float Size)
	{
		return FMath::Clamp(FMath::PerlinNoise3D(Point / Size) * 1.4f, -1.f, 1.f);
	}

	/** Part de roche (0 à 1) dans un point de cette densité. */
	float Fill(float Density, float Step)
	{
		return FMath::Clamp(Density / Step + 0.5f, 0.f, 1.f);
	}
}

ASFVeinVolume::ASFVeinVolume()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

/** Event : aperçu dans l'éditeur. */
void ASFVeinVolume::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Rebuild();
}

/** Event : génère la roche au début du jeu. */
void ASFVeinVolume::BeginPlay()
{
	Super::BeginPlay();
	Rebuild();
}

/** Régénère tout : contenu de la roche puis surface. */
void ASFVeinVolume::Rebuild()
{
	Generate();
	CreateChunks();
	for (int32 Index = 0; Index < Chunks.Num(); ++Index)
	{
		BuildChunk(Index);
		// La première collision est prête tout de suite ; les suivantes se calculent sans bloquer le jeu.
		Chunks[Index]->bUseAsyncCooking = true;
	}
}

/** Prépare une grille vide de cette taille (cm), dont le coin bas est à Corner dans le repère de l'acteur. */
void ASFVeinVolume::Allocate(const FVector& Corner, const FVector& Size)
{
	TriangleSize = FMath::Clamp(TriangleSize, 20.f, 100.f);
	GridCorner = Corner;
	Samples = FIntVector(FMath::CeilToInt(Size.X / TriangleSize), FMath::CeilToInt(Size.Y / TriangleSize),
		FMath::CeilToInt(Size.Z / TriangleSize)) + FIntVector(Padding * 2 + 1);
	const int32 Total = Samples.X * Samples.Y * Samples.Z;
	Density.SetNumUninitialized(Total);
	Solid.SetNumUninitialized(Total);
	Contents.Init(Rock, Total);
	SeamPurity.Init(0.f, Total);
	PendingOre.Init(0.f, Seams.Num());
}

/** Richesse (0 à 1) d'un point selon le cœur le plus proche. */
float ASFVeinVolume::GetRichness(const FVector& Local, const TArray<FVector>& Hearts) const
{
	float Nearest = UE_BIG_NUMBER;
	for (const FVector& Heart : Hearts)
	{
		Nearest = FMath::Min(Nearest, static_cast<float>((Local - Heart).Size()));
	}
	const FVector2f Distances(HeartCoreRadius, FMath::Max(HeartRange, HeartCoreRadius + 1.f));
	return FMath::GetMappedRangeValueClamped(Distances, FVector2f(1.f, 0.f), Nearest);
}

/** Remplit la roche : relief, bords incassables, filons, chambres. */
void ASFVeinVolume::Generate()
{
	GridSize = FIntVector(FMath::Clamp(GridSize.X, 2, 64), FMath::Clamp(GridSize.Y, 3, 64), FMath::Clamp(GridSize.Z, 3, 32));
	const FVector Size = FVector(GridSize) * CellSize;
	Allocate(FVector::ZeroVector, Size);

	FRandomStream Random(Seed);
	for (int32 Index = 0; Index < FMath::Min(Seams.Num(), 200); ++Index)
	{
		TraceSeam(Index, Random);
	}

	const FVector NoiseOffset(Seed * 137.f, Seed * 71.f, Seed * 29.f);
	const float Deep = TriangleSize * 4.f;
	for (int32 X = 0; X < Samples.X; ++X)
	{
		for (int32 Y = 0; Y < Samples.Y; ++Y)
		{
			for (int32 Z = 0; Z < Samples.Z; ++Z)
			{
				const FIntVector Sample(X, Y, Z);
				const FVector Point = ToLocal(Sample);
				const float Relief = Roughness * (0.7f * Lumps(Point + NoiseOffset, 260.f) + 0.3f * Lumps(Point - NoiseOffset, 80.f));
				// Paroi ouverte : elle ondule juste derrière la face -X.
				const float Front = Point.X - Roughness - 5.f - Relief;
				// Sol incassable et plat, pour marcher et poser des machines ; les autres bords suivent le relief.
				// Devant la paroi, il plonge sous le sol de la salle.
				const float Floor = CellSize - 1.f - Point.Z - FMath::Max(-Point.X, 0.f);
				const float Shell = FMath::Max3(Point.X - (Size.X - CellSize), Point.Z - (Size.Z - CellSize),
					FMath::Max(CellSize - Point.Y, Point.Y - (Size.Y - CellSize))) + Relief * 0.5f;
				const float Fixed = FMath::Max(FMath::Min(Front, Shell), Floor);

				float Value = FMath::Min(Front, Deep);
				for (const FSFVeinChamber& Chamber : Chambers)
				{
					const FVector Min = FVector(Chamber.MinCell) * CellSize;
					const FVector Max = Min + FVector(Chamber.Size) * CellSize;
					const FVector Outside = FVector::Max(Min - Point, Point - Max);
					Value = FMath::Min(Value, static_cast<float>(Outside.GetMax()) + Relief * 0.6f);
				}
				const int32 Index = ToIndex(Sample);
				Solid[Index] = FMath::Clamp(Fixed, -Deep, Deep);
				Density[Index] = FMath::Clamp(FMath::Max(Value, Fixed), -Deep, Deep);
				if (Fixed > 0.f)
				{
					Contents[Index] = Bedrock;
				}
			}
		}
	}
}

/** Trace un filon dans la roche. */
void ASFVeinVolume::TraceSeam(int32 SeamIndex, FRandomStream& Random)
{
	const FSFVeinSeam& Seam = Seams[SeamIndex];
	const FVector Start = (FVector(Seam.StartCell) + FVector(0.5)) * CellSize;
	const FVector End = (FVector(Seam.EndCell) + FVector(0.5)) * CellSize;
	const FVector Along = (End - Start).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	FVector Side;
	FVector Up;
	Along.FindBestAxisVectors(Side, Up);
	// Deux ondes par axe : le filon serpente mais passe bien par ses deux bouts.
	const float PhaseA = Random.FRandRange(0.f, UE_TWO_PI);
	const float PhaseB = Random.FRandRange(0.f, UE_TWO_PI);
	const float Radius = Seam.Radius * CellSize;

	// Cœurs du même minerai placés dans ce massif : plus la roche en est proche, plus elle est pure.
	TArray<FVector> Hearts;
	const FBox Inside(FVector::ZeroVector, FVector(GridSize) * CellSize);
	for (TActorIterator<ASFDepositV2> It(GetWorld()); It; ++It)
	{
		const FVector Heart = GetActorTransform().InverseTransformPosition(It->GetActorLocation());
		if (It->bEndless && It->MineralClass == Seam.MineralClass && Inside.IsInsideOrOn(Heart))
		{
			Hearts.Add(Heart);
		}
	}
	const int32 Steps = FMath::Max(FMath::CeilToInt((End - Start).Size() / TriangleSize), 1);
	const int32 Reach = FMath::CeilToInt(Radius * 1.3f / TriangleSize);
	for (int32 Step = 0; Step <= Steps; ++Step)
	{
		const float Alpha = static_cast<float>(Step) / Steps;
		const float Ends = FMath::Sin(Alpha * UE_PI);
		const FVector Point = FMath::Lerp(Start, End, Alpha)
			+ (Side * FMath::Sin(Alpha * 7.f + PhaseA) + Up * FMath::Sin(Alpha * 9.f + PhaseB) * 0.6f) * Seam.Wander * CellSize * Ends;
		const FIntVector Centre = ToSample(Point);
		for (int32 X = -Reach; X <= Reach; ++X)
		{
			for (int32 Y = -Reach; Y <= Reach; ++Y)
			{
				for (int32 Z = -Reach; Z <= Reach; ++Z)
				{
					const FIntVector Sample = Centre + FIntVector(X, Y, Z);
					if (!IsSample(Sample) || Contents[ToIndex(Sample)] != Rock)
					{
						continue;
					}
					const FVector Local = ToLocal(Sample);
					if ((Local - Point).Size() < Radius * (0.95f + 0.35f * Lumps(Local, 110.f)))
					{
						Contents[ToIndex(Sample)] = static_cast<uint8>(FirstSeam + SeamIndex);
						const float Richness = Hearts.Num() > 0 ? GetRichness(Local, Hearts) : Alpha;
						SeamPurity[ToIndex(Sample)] = FMath::Lerp(static_cast<float>(Seam.PurityStart), static_cast<float>(Seam.PurityEnd), Richness);
					}
				}
			}
		}
	}
}

/** Crée les morceaux de surface. */
void ASFVeinVolume::CreateChunks()
{
	TArray<UProceduralMeshComponent*> Old;
	GetComponents<UProceduralMeshComponent>(Old);
	for (UProceduralMeshComponent* Component : Old)
	{
		Component->DestroyComponent();
	}
	Chunks.Reset();
	ChunkCount = FIntVector(FMath::DivideAndRoundUp(Samples.X, ChunkSize), FMath::DivideAndRoundUp(Samples.Y, ChunkSize),
		FMath::DivideAndRoundUp(Samples.Z, ChunkSize));
	for (int32 Index = 0; Index < ChunkCount.X * ChunkCount.Y * ChunkCount.Z; ++Index)
	{
		UProceduralMeshComponent* Component = NewObject<UProceduralMeshComponent>(this, NAME_None, RF_Transient);
		Component->CreationMethod = EComponentCreationMethod::UserConstructionScript;
		Component->SetMobility(EComponentMobility::Movable);
		Component->bUseComplexAsSimpleCollision = true;
		Component->bUseAsyncCooking = false;
		Component->SetCanEverAffectNavigation(false);
		Component->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		// La surface n'a qu'une face : sans ceci, la lumière passerait par l'arrière de la roche.
		Component->bCastShadowAsTwoSided = true;
		Component->SetupAttachment(RootComponent);
		Component->RegisterComponent();
		Chunks.Add(Component);
	}
}

/** Sommet de la surface dans une maille : moyenne des points où elle coupe les arêtes. */
bool ASFVeinVolume::FindSurfacePoint(const FIntVector& Cell, FVector& Out) const
{
	FVector Sum = FVector::ZeroVector;
	int32 Count = 0;
	for (int32 Axis = 0; Axis < 3; ++Axis)
	{
		for (int32 Corner = 0; Corner < 4; ++Corner)
		{
			FIntVector A = Cell;
			A[(Axis + 1) % 3] += Corner & 1;
			A[(Axis + 2) % 3] += Corner >> 1;
			FIntVector B = A;
			B[Axis] += 1;
			const float DensityA = Density[ToIndex(A)];
			const float DensityB = Density[ToIndex(B)];
			if ((DensityA > 0.f) != (DensityB > 0.f))
			{
				Sum += FMath::Lerp(ToLocal(A), ToLocal(B), DensityA / (DensityA - DensityB));
				++Count;
			}
		}
	}
	if (Count == 0)
	{
		return false;
	}
	Out = Sum / Count;

	// Le sommet glisse au hasard le long de la surface : sans cela, on verrait la grille sur les parois plates.
	FVector Gradient = FVector::ZeroVector;
	for (int32 Corner = 0; Corner < 8; ++Corner)
	{
		const FIntVector Offset(Corner & 1, (Corner >> 1) & 1, Corner >> 2);
		Gradient += (FVector(Offset) - FVector(0.5)) * Density[ToIndex(Cell + Offset)];
	}
	const FVector Normal = Gradient.GetSafeNormal();
	const FRandomStream Random(HashCombine(GetTypeHash(ToIndex(Cell)), GetTypeHash(Seed)));
	const FVector Slide(Random.FRandRange(-0.26f, 0.26f), Random.FRandRange(-0.26f, 0.26f), Random.FRandRange(-0.26f, 0.26f));
	Out += FVector::VectorPlaneProject(Slide, Normal) * TriangleSize;
	return true;
}

/** Numéro du point le plus proche, ou INDEX_NONE hors du massif. */
int32 ASFVeinVolume::GetNearestIndex(const FVector& Local) const
{
	const FIntVector Sample = ToSample(Local);
	return IsSample(Sample) ? ToIndex(Sample) : INDEX_NONE;
}

/** Pureté du filon à cet endroit du monde (0 à 10), ou -1 s'il n'y a pas de filon. */
float ASFVeinVolume::GetPurityAt(const FVector& Location) const
{
	const int32 Index = GetNearestIndex(GetActorTransform().InverseTransformPosition(Location));
	return Contents.IsValidIndex(Index) && Contents[Index] >= FirstSeam ? SeamPurity[Index] : -1.f;
}

/** Recalcule les triangles d'un morceau. */
void ASFVeinVolume::BuildChunk(int32 ChunkIndex)
{
	struct FSection
	{
		TArray<FVector> Vertices;
		TArray<int32> Triangles;
		TArray<FVector> Normals;
		TArray<FColor> Colors;
	};
	TArray<FSection> Sections;
	Sections.SetNum(FirstSeam + Seams.Num());

	const FIntVector Chunk(ChunkIndex / (ChunkCount.Y * ChunkCount.Z), ChunkIndex / ChunkCount.Z % ChunkCount.Y, ChunkIndex % ChunkCount.Z);
	const FIntVector Min = Chunk * ChunkSize;
	const FIntVector Max(FMath::Min(Min.X + ChunkSize, Samples.X - 1), FMath::Min(Min.Y + ChunkSize, Samples.Y - 1),
		FMath::Min(Min.Z + ChunkSize, Samples.Z - 1));
	for (int32 X = Min.X; X < Max.X; ++X)
	{
		for (int32 Y = Min.Y; Y < Max.Y; ++Y)
		{
			for (int32 Z = Min.Z; Z < Max.Z; ++Z)
			{
				const FIntVector Sample(X, Y, Z);
				const bool bSolid = Density[ToIndex(Sample)] > 0.f;
				for (int32 Axis = 0; Axis < 3; ++Axis)
				{
					const int32 AxisB = (Axis + 1) % 3;
					const int32 AxisC = (Axis + 2) % 3;
					FIntVector Next = Sample;
					Next[Axis] += 1;
					if (Sample[AxisB] < 1 || Sample[AxisC] < 1 || (Density[ToIndex(Next)] > 0.f) == bSolid)
					{
						continue;
					}
					// La surface coupe cette arête : un quadrilatère relie les quatre mailles qui l'entourent.
					FVector Quad[4];
					for (int32 Corner = 0; Corner < 4; ++Corner)
					{
						FIntVector Cell = Sample;
						Cell[AxisB] -= (Corner == 0 || Corner == 3) ? 1 : 0;
						Cell[AxisC] -= Corner < 2 ? 1 : 0;
						FindSurfacePoint(Cell, Quad[Corner]);
					}
					if (bSolid)
					{
						Swap(Quad[1], Quad[3]);
					}
					// Diagonale la plus courte : des triangles mieux proportionnés.
					const bool bFlip = FVector::DistSquared(Quad[0], Quad[2]) > FVector::DistSquared(Quad[1], Quad[3]);
					const int32 Corners[2][6] = { { 0, 1, 2, 0, 2, 3 }, { 1, 2, 3, 1, 3, 0 } };
					for (int32 Triangle = 0; Triangle < 2; ++Triangle)
					{
						const int32* Order = &Corners[bFlip ? 1 : 0][Triangle * 3];
						const FVector& A = Quad[Order[0]];
						const FVector& B = Quad[Order[1]];
						const FVector& C = Quad[Order[2]];
						const FVector Cross = FVector::CrossProduct(C - A, B - A);
						if (Cross.SizeSquared() < 1.f)
						{
							continue;
						}
						const FVector Normal = Cross.GetUnsafeNormal();
						const FVector Middle = (A + B + C) / 3.f;
						const int32 Under = GetNearestIndex(Middle - Normal * TriangleSize * 0.4f);
						uint8 Content = Under == INDEX_NONE ? Bedrock : Contents[Under];
						// Une teinte par triangle, pour que les facettes se lisent même sans lumière rasante.
						const uint32 Hash = HashCombine(GetTypeHash(ToIndex(Sample) * 6 + Axis * 2 + Triangle), GetTypeHash(Seed));
						const FRandomStream Random(Hash);
						const uint8 Shade = static_cast<uint8>(Random.RandRange(195, 255));
						FColor Color(Shade, Shade, Shade, 255);
						if (Content >= FirstSeam)
						{
							// Le minerai se lit sur la paroi : clairsemé et terne s'il est pauvre, dense et vif s'il est pur.
							const float Pure = FMath::Clamp(SeamPurity[Under] / 10.f, 0.f, 1.f);
							if (Random.FRand() > FMath::Lerp(OreShownAtPurityZero, 1.f, Pure))
							{
								Content = Rock;
							}
							else
							{
								// Le matériau du minerai lit la teinte dans le rouge et la pureté dans le vert.
								Color.G = static_cast<uint8>(FMath::RoundToInt(Pure * 255.f));
							}
						}
						FSection& Section = Sections[Content];
						for (const FVector& Vertex : { A, B, C })
						{
							Section.Triangles.Add(Section.Vertices.Add(Vertex));
							Section.Normals.Add(Normal);
							Section.Colors.Add(Color);
						}
					}
				}
			}
		}
	}

	UProceduralMeshComponent* Component = Chunks[ChunkIndex];
	// Les anciennes sections sont remplacées une à une, jamais toutes vidées d'abord : la collision d'avant
	// reste ainsi active jusqu'à ce que la nouvelle soit prête.
	int32 Slot = 0;
	for (int32 Index = 0; Index < Sections.Num(); ++Index)
	{
		const FSection& Section = Sections[Index];
		if (Section.Vertices.Num() == 0)
		{
			continue;
		}
		Component->CreateMeshSection(Slot, Section.Vertices, Section.Triangles, Section.Normals, TArray<FVector2D>(), Section.Colors,
			TArray<FProcMeshTangent>(), true);
		UMaterialInterface* Material = GetContentMaterial(static_cast<uint8>(Index));
		Component->SetMaterial(Slot, Material);
		++Slot;
	}
	for (; Slot < Component->GetNumSections(); ++Slot)
	{
		const FProcMeshSection* Section = Component->GetProcMeshSection(Slot);
		if (Section && Section->ProcVertexBuffer.Num() > 0)
		{
			Component->ClearMeshSection(Slot);
		}
	}
}

bool ASFVeinVolume::IsSample(const FIntVector& Sample) const
{
	return Sample.X >= 0 && Sample.Y >= 0 && Sample.Z >= 0 && Sample.X < Samples.X && Sample.Y < Samples.Y && Sample.Z < Samples.Z;
}

int32 ASFVeinVolume::ToIndex(const FIntVector& Sample) const
{
	return (Sample.X * Samples.Y + Sample.Y) * Samples.Z + Sample.Z;
}

/** Position d'un point, dans le repère de l'acteur. */
FVector ASFVeinVolume::ToLocal(const FIntVector& Sample) const
{
	return GridCorner + FVector(Sample - FIntVector(Padding)) * TriangleSize;
}

/** Point de la grille le plus proche, peut-être hors du massif. */
FIntVector ASFVeinVolume::ToSample(const FVector& Local) const
{
	const FVector Scaled = (Local - GridCorner) / TriangleSize;
	return FIntVector(FMath::RoundToInt(Scaled.X), FMath::RoundToInt(Scaled.Y), FMath::RoundToInt(Scaled.Z)) + FIntVector(Padding);
}

/** Centre d'une cellule dans le monde. */
FVector ASFVeinVolume::GetCellCenter(FIntVector Cell) const
{
	return GetActorTransform().TransformPosition((FVector(Cell) + FVector(0.5)) * CellSize);
}

/** Nombre de triangles affichés. */
int32 ASFVeinVolume::GetTriangleCount() const
{
	int32 Count = 0;
	for (UProceduralMeshComponent* Chunk : Chunks)
	{
		for (int32 Section = 0; Chunk && Section < Chunk->GetNumSections(); ++Section)
		{
			Count += Chunk->GetProcMeshSection(Section)->ProcIndexBuffer.Num() / 3;
		}
	}
	return Count;
}

/** Minerais encore dans la roche (estimation). */
int32 ASFVeinVolume::GetOreLeft() const
{
	float Volume = 0.f;
	for (int32 Index = 0; Index < Contents.Num(); ++Index)
	{
		Volume += Contents[Index] >= FirstSeam ? Fill(Density[Index], TriangleSize) : 0.f;
	}
	return FMath::RoundToInt(Volume * FMath::Cube(TriangleSize / 100.f) * OrePerCubicMeter);
}

/** Rayon du trou (cm) creusé par un outil de cette puissance. */
float ASFVeinVolume::GetHoleRadius(float Power, bool bInSeam) const
{
	if (Power <= 0.f)
	{
		return 0.f;
	}
	const float Resistance = FMath::Max(GetRockHardness() * (bInSeam ? SeamHardness : 1.f), 0.1f);
	const float Radius = HoleRadiusAtPowerOne * FMath::Pow(Power / Resistance, PowerExponent);
	return FMath::Clamp(Radius, MinHoleRadius, FMath::Max(MinHoleRadius, MaxHoleRadius));
}

/** Dureté de la roche à cet endroit du massif. */
float ASFVeinVolume::GetRockHardness() const
{
	return Hardness;
}

/** Explosion : ce rayon vaut pour une roche de dureté 1. */
float ASFVeinVolume::Blast(const FVector& Center, float Radius)
{
	return Carve(Center, Radius / FMath::Pow(FMath::Max(GetRockHardness(), 0.1f), PowerExponent), FVector::UpVector);
}

/** Matériau d'un contenu : roche, roche incassable ou filon. */
UMaterialInterface* ASFVeinVolume::GetContentMaterial(uint8 Content) const
{
	if (Content == Rock)
	{
		return RockMaterial;
	}
	if (Content == Bedrock)
	{
		return BedrockMaterial;
	}
	return Seams.IsValidIndex(Content - FirstSeam) ? Seams[Content - FirstSeam].OreMaterial : nullptr;
}

/** Minerai donné par un filon. */
TSubclassOf<ASFMineralBase> ASFVeinVolume::GetSeamMineral(int32 SeamIndex) const
{
	return Seams.IsValidIndex(SeamIndex) ? Seams[SeamIndex].MineralClass : nullptr;
}

/** Coup d'outil : creuse au point touché selon la puissance. */
float ASFVeinVolume::MineAt(const FHitResult& Hit, float Power)
{
	// Le contenu se lit juste derrière la paroi touchée.
	const int32 Index = GetNearestIndex(GetActorTransform().InverseTransformPosition(Hit.ImpactPoint - Hit.ImpactNormal * TriangleSize * 0.5f));
	const float Radius = GetHoleRadius(Power, Contents.IsValidIndex(Index) && Contents[Index] >= FirstSeam);
	// Le centre reste un peu devant la paroi : le trou est plus large que profond.
	return Carve(Hit.ImpactPoint + Hit.ImpactNormal * Radius * 0.2f, Radius, Hit.ImpactNormal);
}

/** Creuse un trou de ce rayon autour d'un point. */
float ASFVeinVolume::Carve(const FVector& Center, float Radius, const FVector& PopDirection)
{
	if (Radius <= 0.f || Density.Num() == 0)
	{
		return 0.f;
	}
	const FVector Local = GetActorTransform().InverseTransformPosition(Center);
	const FVector Scaled = (Local - GridCorner) / TriangleSize + FVector(Padding);
	// Marge de quelques points : de quoi repérer la roche qui ne tient plus à rien.
	const int32 Reach = FMath::CeilToInt(FMath::Max(Radius, TriangleSize) * 1.25f / TriangleSize) + 3;
	const FIntVector Middle(FMath::RoundToInt(Scaled.X), FMath::RoundToInt(Scaled.Y), FMath::RoundToInt(Scaled.Z));
	FIntVector Min;
	FIntVector Max;
	for (int32 Axis = 0; Axis < 3; ++Axis)
	{
		Min[Axis] = FMath::Max(Middle[Axis] - Reach, 0);
		Max[Axis] = FMath::Min(Middle[Axis] + Reach, Samples[Axis] - 1);
		if (Min[Axis] > Max[Axis])
		{
			return 0.f;
		}
	}

	// Un trou plus petit qu'un triangle tomberait entre les points de la grille : il use alors la roche peu à peu.
	const float Bite = FMath::Min(FMath::Cube(Radius / TriangleSize), 1.f);
	const float Reached = FMath::Max(Radius, TriangleSize);
	TMap<int32, float> Before;
	// Un décalage par trou : deux trous n'ont jamais la même forme.
	const FVector Shape = FMath::VRand() * 1000.f;
	for (int32 X = Min.X; X <= Max.X; ++X)
	{
		for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
		{
			for (int32 Z = Min.Z; Z <= Max.Z; ++Z)
			{
				const FIntVector Sample(X, Y, Z);
				const int32 Index = ToIndex(Sample);
				Before.Add(Index, Density[Index]);
				const FVector Point = ToLocal(Sample);
				const float Edge = Reached * (1.f + 0.2f * Lumps(Point + Shape, Reached * 0.8f));
				const float Carved = FMath::Max(FMath::Min(Density[Index], static_cast<float>((Point - Local).Size()) - Edge), Solid[Index]);
				Density[Index] = Bite < 1.f ? FMath::Lerp(Density[Index], Carved, Bite) : Carved;
			}
		}
	}
	RemoveFloatingRock(Min, Max);

	// Bilan : volume retiré, minerai gagné et zone à redessiner.
	float Removed = 0.f;
	TArray<float> SeamRemoved;
	TArray<float> PuritySum;
	TArray<TArray<FVector>> SeamSpots;
	SeamRemoved.Init(0.f, Seams.Num());
	PuritySum.Init(0.f, Seams.Num());
	SeamSpots.SetNum(Seams.Num());
	const float SampleVolume = FMath::Cube(TriangleSize / 100.f);
	FIntVector DirtyMin = Max;
	FIntVector DirtyMax = Min;
	for (int32 X = Min.X; X <= Max.X; ++X)
	{
		for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
		{
			for (int32 Z = Min.Z; Z <= Max.Z; ++Z)
			{
				const FIntVector Sample(X, Y, Z);
				const int32 Index = ToIndex(Sample);
				const float Old = Before[Index];
				if (Density[Index] == Old)
				{
					continue;
				}
				for (int32 Axis = 0; Axis < 3; ++Axis)
				{
					DirtyMin[Axis] = FMath::Min(DirtyMin[Axis], Sample[Axis]);
					DirtyMax[Axis] = FMath::Max(DirtyMax[Axis], Sample[Axis]);
				}
				const float Lost = (Fill(Old, TriangleSize) - Fill(Density[Index], TriangleSize)) * SampleVolume;
				Removed += Lost;
				const int32 Seam = Contents[Index] - FirstSeam;
				if (Seam >= 0 && Lost > 0.f)
				{
					SeamRemoved[Seam] += Lost;
					PuritySum[Seam] += Lost * SeamPurity[Index];
					if (Density[Index] < -TriangleSize * 0.5f)
					{
						SeamSpots[Seam].Add(ToLocal(Sample));
					}
				}
			}
		}
	}
	if (DirtyMin.X > DirtyMax.X)
	{
		return 0.f;
	}

	// Un point modifie les mailles voisines, donc parfois le morceau d'à côté.
	FIntVector First;
	FIntVector Last;
	for (int32 Axis = 0; Axis < 3; ++Axis)
	{
		First[Axis] = FMath::Max(DirtyMin[Axis] - 1, 0) / ChunkSize;
		Last[Axis] = FMath::Min(DirtyMax[Axis] + 1, Samples[Axis] - 1) / ChunkSize;
	}
	for (int32 X = First.X; X <= Last.X; ++X)
	{
		for (int32 Y = First.Y; Y <= Last.Y; ++Y)
		{
			for (int32 Z = First.Z; Z <= Last.Z; ++Z)
			{
				BuildChunk((X * ChunkCount.Y + Y) * ChunkCount.Z + Z);
			}
		}
	}
	if (Removed < 0.001f)
	{
		return Removed;
	}

	for (int32 Seam = 0; Seam < Seams.Num(); ++Seam)
	{
		if (SeamRemoved[Seam] <= 0.f)
		{
			continue;
		}
		PendingOre[Seam] += SeamRemoved[Seam] * OrePerCubicMeter;
		const int32 Count = FMath::Min(FMath::FloorToInt(PendingOre[Seam]), GMaxOrePerHole);
		PendingOre[Seam] -= Count;
		for (int32 Ore = 0; Ore < Count; ++Ore)
		{
			const FVector Spot = SeamSpots[Seam].Num() > 0
				? GetActorTransform().TransformPosition(SeamSpots[Seam][FMath::RandRange(0, SeamSpots[Seam].Num() - 1)])
				: Center + PopDirection * 20.f;
			SpawnOre(Spot, Seam, PuritySum[Seam] / SeamRemoved[Seam], PopDirection);
		}
	}
	const int32 Debris = FMath::Clamp(FMath::RoundToInt(DebrisPerHole * Radius / 50.f), 1, 16);
	SpawnDebris(Center, PopDirection, Debris, Radius * 0.5f);
	// Plus le trou est grand, plus le son est fort et grave.
	const float Loudness = FMath::GetMappedRangeValueClamped(FVector2f(30.f, 200.f), FVector2f(0.45f, 1.f), Radius);
	UGameplayStatics::PlaySoundAtLocation(this, SFPickSound(BreakSounds, LastBreakSound), Center, FRotator::ZeroRotator, Loudness,
		FMath::FRandRange(0.92f, 1.08f) * FMath::GetMappedRangeValueClamped(FVector2f(30.f, 200.f), FVector2f(1.1f, 0.75f), Radius), 0.f, Attenuation);
	WakeItemsAround(Center, Radius + 100.f);
	return Removed;
}

/** Supprime les morceaux de roche qui flottent : ceux qui ne touchent ni le bord de la zone ni la roche incassable. */
void ASFVeinVolume::RemoveFloatingRock(const FIntVector& Min, const FIntVector& Max)
{
	const FIntVector Size = Max - Min + FIntVector(1);
	TArray<bool> Visited;
	Visited.Init(false, Size.X * Size.Y * Size.Z);
	TArray<FIntVector> Group;
	for (int32 Start = 0; Start < Visited.Num(); ++Start)
	{
		const FIntVector First = Min + FIntVector(Start / (Size.Y * Size.Z), Start / Size.Z % Size.Y, Start % Size.Z);
		if (Visited[Start] || Density[ToIndex(First)] <= 0.f)
		{
			continue;
		}
		Visited[Start] = true;
		Group.Reset();
		Group.Add(First);
		bool bHeld = false;
		for (int32 Current = 0; Current < Group.Num(); ++Current)
		{
			const FIntVector Sample = Group[Current];
			bHeld |= Solid[ToIndex(Sample)] > 0.f;
			for (int32 Side = 0; Side < 6; ++Side)
			{
				const int32 Axis = Side / 2;
				FIntVector Next = Sample;
				Next[Axis] += Side % 2 == 0 ? 1 : -1;
				if (Next[Axis] < Min[Axis] || Next[Axis] > Max[Axis])
				{
					bHeld = true;
					continue;
				}
				const FIntVector Local = Next - Min;
				bool& bSeen = Visited[(Local.X * Size.Y + Local.Y) * Size.Z + Local.Z];
				if (!bSeen && Density[ToIndex(Next)] > 0.f)
				{
					bSeen = true;
					Group.Add(Next);
				}
			}
		}
		if (!bHeld)
		{
			for (const FIntVector& Sample : Group)
			{
				Density[ToIndex(Sample)] = -TriangleSize * 0.5f;
			}
		}
	}
}

/** Fait tomber un minerai du filon. */
void ASFVeinVolume::SpawnOre(const FVector& Location, int32 SeamIndex, float BasePurity, const FVector& PopDirection)
{
	const TSubclassOf<ASFMineralBase> MineralClass = GetSeamMineral(SeamIndex);
	if (!MineralClass)
	{
		return;
	}
	const FSFVeinSeam& Seam = Seams[SeamIndex];
	const FTransform Where(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), Location);
	ASFMineralBase* Mineral = GetWorld()->SpawnActorDeferred<ASFMineralBase>(MineralClass, Where, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Mineral)
	{
		return;
	}
	Mineral->InitSpawn(15.f, 1.f, false, 10.f, 1.f, -1.f, false, 10);
	Mineral->FinishSpawning(Where);

	const int32 Purity = FMath::Clamp(FMath::RoundToInt(BasePurity) + FMath::RandRange(-PurityJitter, PurityJitter), 0, 10);
	Mineral->bShiny = FMath::FRand() < ShinyChance;
	Mineral->SetPurity(Purity);
	Mineral->UpdateGeodeVisuals();
	// Le chariot de vente vend « Value » : la pureté du filon y est donc écrite directement.
	Mineral->Value *= FMath::Lerp(ValueAtPurityZero, ValueAtPurityMax, Purity / 10.f);

	if (UStaticMeshComponent* Mesh = Mineral->GetItemMeshComponent())
	{
		Mesh->SetPhysicsLinearVelocity(PopDirection * 180.f + FVector(0.f, 0.f, 120.f));
	}
	UGameplayStatics::PlaySoundAtLocation(this, OreSound, Where.GetLocation(), FRotator::ZeroRotator, 0.7f,
		FMath::FRandRange(0.9f, 1.2f), 0.f, Attenuation);
}

/** Éclats de roche physiques. */
void ASFVeinVolume::SpawnDebris(const FVector& Center, const FVector& PopDirection, int32 Count, float Spread)
{
	if (!DebrisClass || DebrisMeshes.Num() == 0)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector Offset = Count > 1 ? FMath::VRand() * Spread : FVector::ZeroVector;
		if (ASFDepositDebris* Debris = GetWorld()->SpawnActor<ASFDepositDebris>(DebrisClass, Center + Offset, FRotator::ZeroRotator, Params))
		{
			const FVector Impulse = PopDirection * FMath::FRandRange(100.f, 300.f) + FMath::VRand() * 150.f + FVector(0.f, 0.f, 150.f);
			Debris->Setup(DebrisMeshes[FMath::RandRange(0, DebrisMeshes.Num() - 1)], Impulse, 4.f);
			// Un éclat ne doit pas masquer la roche visée par la pioche.
			if (UPrimitiveComponent* Body = Debris->FindComponentByClass<UPrimitiveComponent>())
			{
				Body->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
				// Les éclats ont la couleur de la roche d'où ils viennent.
				if (UMaterialInterface* Material = GetContentMaterial(Rock))
				{
					Body->SetMaterial(0, Material);
				}
			}
		}
	}
}

/** Réveille les objets posés sur la roche disparue. */
void ASFVeinVolume::WakeItemsAround(const FVector& Center, float Radius) const
{
	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity,
		FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllDynamicObjects), FCollisionShape::MakeSphere(Radius));
	for (const FOverlapResult& Overlap : Overlaps)
	{
		UPrimitiveComponent* Component = Overlap.GetComponent();
		if (Component && Component->IsSimulatingPhysics())
		{
			Component->WakeRigidBody();
		}
	}
}
