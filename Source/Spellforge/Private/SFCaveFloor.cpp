#include "SFCaveFloor.h"
#include "SFDepositV2.h"
#include "SFMagicHeart.h"
#include "SFMineralBase.h"
#include "Async/ParallelFor.h"
#include "Engine/World.h"

namespace
{
	/** Épaisseur de roche incassable générée autour de la grotte (cm). */
	constexpr float GBedrockThickness = 200.f;

	/** Irrégularité maximale du contour et des cavités (part du rayon). */
	constexpr float GOuterBulge = 0.13f;
	constexpr float GCavityBulge = 0.15f;

	/** Puits de l'ascenseur : épaisseur de sa coque incassable, demi-largeur et hauteur de sa porte, fosse sous la cabine (cm). */
	constexpr float GShaftShell = 120.f;
	constexpr float GDoorHalfWidth = 130.f;
	constexpr float GDoorHeight = 300.f;
	constexpr float GShaftPit = 80.f;

	/** Bruit doux entre -1 et 1 ; Size est la taille des bosses (cm). */
	float CaveLumps(const FVector& Point, float Size)
	{
		return FMath::Clamp(FMath::PerlinNoise3D(Point / Size) * 1.4f, -1.f, 1.f);
	}

	/** Bruit autour d'un cercle, entre -1 et 1 : il se referme sur lui-même. */
	float RingNoise(float Angle, float Lobes, float Offset)
	{
		return FMath::Clamp(FMath::PerlinNoise3D(FVector(FMath::Cos(Angle) * Lobes + Offset, FMath::Sin(Angle) * Lobes - Offset, Offset * 0.37f)) * 1.6f, -1.f, 1.f);
	}

	float AngleOf(const FVector& Point)
	{
		return FMath::Atan2(Point.Y, Point.X);
	}

	FVector OnCircle(float Angle, float Distance, float Height)
	{
		return FVector(FMath::Cos(Angle) * Distance, FMath::Sin(Angle) * Distance, Height);
	}
}

ASFCaveFloor::ASFCaveFloor()
{
	// Le minerai doit être pauvre au bord de la salle et s'enrichir en s'enfonçant.
	HeartRange = 1000.f;
	SeamHardness = 0.8f;
}

/** Thème de cet étage, ou nul s'il n'y en a aucun. */
const FSFCaveTheme* ASFCaveFloor::GetTheme() const
{
	return Themes.Num() > 0 ? &Themes[FMath::Clamp(FloorNumber - 1, 0, Themes.Num() - 1)] : nullptr;
}

/** Dureté de la roche de cet étage. */
float ASFCaveFloor::GetRockHardness() const
{
	return Hardness * FMath::Pow(HardnessPerFloor, static_cast<float>(FMath::Max(FloorNumber, 1) - 1));
}

/** Matériau d'un contenu, selon le thème de l'étage. */
UMaterialInterface* ASFCaveFloor::GetContentMaterial(uint8 Content) const
{
	UMaterialInterface* Themed = nullptr;
	if (const FSFCaveTheme* Theme = GetTheme())
	{
		Themed = Content == Rock ? Theme->RockMaterial : Content == Bedrock ? Theme->BedrockMaterial : Theme->OreMaterial;
	}
	return Themed ? Themed : Super::GetContentMaterial(Content);
}

/** Minerai de l'étage. */
TSubclassOf<ASFMineralBase> ASFCaveFloor::GetSeamMineral(int32 SeamIndex) const
{
	const FSFCaveTheme* Theme = GetTheme();
	return Theme && Theme->MineralClass ? Theme->MineralClass : Super::GetSeamMineral(SeamIndex);
}

float ASFCaveFloor::GetRadiusOf(int32 Floor) const
{
	return FirstRadius * FMath::Pow(1.f + RadiusGrowth, static_cast<float>(FMath::Max(Floor, 1) - 1));
}

float ASFCaveFloor::GetHeightOf(int32 Floor) const
{
	return FirstHeight * FMath::Pow(1.f + HeightGrowth, static_cast<float>(FMath::Max(Floor, 1) - 1));
}

float ASFCaveFloor::GetCaveRadius() const
{
	return GetRadiusOf(FloorNumber);
}

float ASFCaveFloor::GetCaveHeight() const
{
	return GetHeightOf(FloorNumber);
}

/** Différence de hauteur entre le sol de cet étage et celui du suivant. */
float ASFCaveFloor::GetDropToNextFloor() const
{
	// Les deux épaisseurs de roche incassable se touchent : plafond du dessous, sol du dessus.
	return GetHeightOf(FloorNumber + 1) + GBedrockThickness * 2.f;
}

int32 ASFCaveFloor::GetHeartCount() const
{
	return FMath::Clamp(FirstHearts + HeartsPerFloor * (FMath::Max(FloorNumber, 1) - 1), 1, 32);
}

int32 ASFCaveFloor::GetLinkedCount() const
{
	return FMath::Clamp(FirstLinkedVeins + (FMath::Max(FloorNumber, 1) - 1) / 2, 1, GetHeartCount());
}

TArray<FVector> ASFCaveFloor::GetHeartLocations() const
{
	TArray<FVector> World;
	for (const FVector& Heart : Hearts)
	{
		World.Add(GetActorTransform().TransformPosition(Heart));
	}
	return World;
}

TArray<FVector> ASFCaveFloor::GetOutcrops() const
{
	TArray<FVector> World;
	for (const FVector& Outcrop : Outcrops)
	{
		World.Add(GetActorTransform().TransformPosition(Outcrop));
	}
	return World;
}

/** Rayon du contour incassable dans cette direction. */
float ASFCaveFloor::GetOuterEdge(float Angle) const
{
	return GetCaveRadius() * (1.f + GOuterBulge * RingNoise(Angle, 1.7f, Seed * 3.17f + 0.5f + (FloorNumber - 1) * 11.3f));
}

/** Rayon de la salle dans cette direction : jamais plus petit que la salle faite à la main. */
float ASFCaveFloor::GetRoomEdge(float Angle) const
{
	// Devant l'ascenseur, le mur reste droit : la porte y est posée à la main.
	const float FromDoor = FMath::Abs(FMath::FindDeltaAngleRadians(Angle, FMath::DegreesToRadians(ElevatorAngle)));
	const float Free = bElevatorDown || bElevatorUp ? FMath::SmoothStep(0.2f, 0.4f, FromDoor) : 1.f;
	return RoomRadius + WallVariation * Free * (0.5f + 0.5f * RingNoise(Angle, 2.2f, Seed * 5.31f + 9.5f + (FloorNumber - 1) * 7.9f));
}

/** Hauteur du plafond de la salle à cette distance du centre. */
float ASFCaveFloor::GetCeilingHeight(float Distance) const
{
	const float Alpha = (Distance - LightShaftRadius) / FMath::Max(RoomRadius - LightShaftRadius, 1.f);
	return Alpha <= 0.f ? RoomHeight : FMath::Lerp(RoomHeight, RimHeight, FMath::Square(Alpha));
}

/** Calcule le puits de l'ascenseur. */
ASFCaveFloor::FShaft ASFCaveFloor::MakeShaft() const
{
	// Ne dépend ni de la graine ni de l'étage : le puits est vertical à travers toute la mine.
	FShaft Shaft;
	Shaft.Angle = FMath::DegreesToRadians(ElevatorAngle);
	Shaft.AxisDistance = RoomRadius + 60.f + ElevatorHalfSize;
	Shaft.Bottom = bElevatorDown ? -UE_BIG_NUMBER : -GShaftPit;
	Shaft.Top = bElevatorUp ? UE_BIG_NUMBER : ElevatorHeadroom;
	Shaft.Axis = FVector2D(FMath::Cos(Shaft.Angle), FMath::Sin(Shaft.Angle)) * Shaft.AxisDistance;
	return Shaft;
}

/** Distance au puits et à sa porte : négative dedans. */
float ASFCaveFloor::GetShaftDistance(const FShaft& Shaft, const FVector& Point, bool& bShell) const
{
	const FVector2D Outward = Shaft.Axis / Shaft.AxisDistance;
	const float Forward = FVector2D::DotProduct(FVector2D(Point), Outward);
	const float Lateral = FMath::Abs(FVector2D::CrossProduct(Outward, FVector2D(Point)));
	const float Height = Point.Z;
	const float Column = FMath::Max(FMath::Max(FMath::Abs(Forward - Shaft.AxisDistance), Lateral) - ElevatorHalfSize,
		FMath::Max(Shaft.Bottom - Height, Height - Shaft.Top));
	const float Door = FMath::Max(FMath::Max(Lateral - GDoorHalfWidth, FMath::Max(-Height, Height - GDoorHeight)),
		FMath::Max(RoomRadius - 150.f - Forward, Forward - Shaft.AxisDistance));
	bShell = Forward > RoomRadius + 10.f;
	return FMath::Min(Column, Door);
}

/** Rayon du cylindre que les filons contournent. */
float ASFCaveFloor::GetShaftClearance() const
{
	return ElevatorHalfSize * UE_SQRT_2 + GShaftShell + VeinRadius;
}

/** Place de l'ascenseur à cet étage : au sol, au milieu de son puits, l'axe X vers la salle. */
FTransform ASFCaveFloor::GetElevatorTransform() const
{
	const FShaft Shaft = MakeShaft();
	return FTransform(FRotator(0.f, ElevatorAngle + 180.f, 0.f), FVector(Shaft.Axis, 0.f)) * GetActorTransform();
}

/** Event : fait apparaître les cœurs. */
void ASFCaveFloor::BeginPlay()
{
	Super::BeginPlay();
	const FSFCaveTheme* Theme = GetTheme();
	const TSubclassOf<ASFDepositV2> HeartToSpawn = Theme && Theme->HeartClass ? Theme->HeartClass : HeartClass;
	if (!HeartToSpawn)
	{
		return;
	}
	for (int32 Index = 0; Index < Hearts.Num(); ++Index)
	{
		const FVector Location = GetActorTransform().TransformPosition(Hearts[Index] - FVector(0.f, 0.f, HeartCenterHeight));
		const FTransform Where(FRotator(0.f, Index * 77.f, 0.f), Location);
		ASFDepositV2* Heart = GetWorld()->SpawnActorDeferred<ASFDepositV2>(HeartToSpawn, Where, this, nullptr,
			ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		ASFMagicHeart* Magic = Cast<ASFMagicHeart>(Heart);
		if (Magic)
		{
			Magic->LookSeed = Seed * 101 + FloorNumber * 13 + Index;
		}
		if (Heart)
		{
			Heart->FinishSpawning(Where);
		}
		if (Magic && Threads.IsValidIndex(Index))
		{
			TArray<TArray<FVector>> Paths = Threads[Index];
			for (TArray<FVector>& Path : Paths)
			{
				for (FVector& Point : Path)
				{
					Point = GetActorTransform().TransformPosition(Point);
				}
			}
			Magic->SetThreads(Paths);
		}
	}
}

/** Remplit la grotte autour de la salle : contour, cavités et filons. */
void ASFCaveFloor::Generate()
{
	const float Reach = GetCaveRadius() * (1.f + GOuterBulge) + GBedrockThickness;
	const float Height = GetCaveHeight();
	Allocate(FVector(-Reach, -Reach, -GBedrockThickness), FVector(Reach * 2.f, Reach * 2.f, Height + GBedrockThickness * 2.f));
	HeartCoreRadius = CavityRadius;

	Shafts.Reset();
	if (bElevatorDown || bElevatorUp)
	{
		Shafts.Add(MakeShaft());
	}

	FRandomStream Random(Seed * 7919 + FloorNumber);
	PlaceHearts(Random);

	const FVector NoiseOffset(Seed * 137.f, Seed * 71.f, Seed * 29.f);
	const float Deep = TriangleSize * 4.f;
	ParallelFor(Samples.X, [&](int32 X)
	{
		for (int32 Y = 0; Y < Samples.Y; ++Y)
		{
			const FVector Column = ToLocal(FIntVector(X, Y, 0));
			const float Distance = Column.Size2D();
			const float Angle = AngleOf(Column);
			const float Outer = GetOuterEdge(Angle);
			const float Room = GetRoomEdge(Angle);
			const bool bInHole = Distance < LightShaftRadius + 160.f;
			const float Hole = Distance - (LightShaftRadius + 60.f);
			// Sous la salle, le sol généré se cache sous celui fait à la main ; il remonte au pied du mur.
			const float Ground = -40.f * (1.f - FMath::SmoothStep(RoomRadius - 160.f, RoomRadius - 20.f, Distance));
			// Même chose au plafond : la roche générée reste juste au-dessus.
			const float Ceiling = GetCeilingHeight(Distance) + 50.f * (1.f - FMath::SmoothStep(RoomRadius - 100.f, RoomRadius + 20.f, Distance));
			for (int32 Z = 0; Z < Samples.Z; ++Z)
			{
				const FVector Point = ToLocal(FIntVector(X, Y, Z));
				const float Relief = Roughness * (0.7f * CaveLumps(Point + NoiseOffset, 260.f) + 0.3f * CaveLumps(Point - NoiseOffset, 80.f));
				const float Large = 90.f * CaveLumps(Point + NoiseOffset * 2.f, 600.f);
				// Le relief ne creuse que vers l'extérieur : la marge autour des cavités est toujours respectée.
				const float Bumps = FMath::Abs(Relief) + FMath::Abs(Large) * 0.5f;
				const float PointZ = Point.Z;
				float Fixed = FMath::Max3(Distance - Outer - Bumps, Ground - PointZ, PointZ - Height - Bumps);
				// Au-dessus de la salle et le long de son plafond, la roche est incassable : on ne creuse pas derrière le décor.
				Fixed = FMath::Max(Fixed, FMath::Min(PointZ - Ceiling, GetCollarRadius() - Distance));

				// Les bosses du mur ne creusent que vers la roche : la salle faite à la main reste libre.
				float Value = FMath::Max(Distance - Room - Bumps * 0.6f * FMath::Clamp((Room - RoomRadius) / 40.f, 0.f, 1.f), PointZ - Ceiling);
				for (const FVector& Heart : Hearts)
				{
					const float Away = (Point - Heart).Size();
					if (Away < CavityRadius * 2.f)
					{
						Value = FMath::Min(Value, Away - CavityRadius * (1.f + GCavityBulge * CaveLumps(Point - NoiseOffset * 3.f, 240.f)));
					}
				}
				if (bInHole && (PointZ > RoomHeight - 200.f || (bHoleInFloor && PointZ < 60.f)))
				{
					Value = FMath::Min(Value, Hole);
					Fixed = FMath::Min(Fixed, Hole);
				}
				bool bLining = false;
				for (const FShaft& Shaft : Shafts)
				{
					bool bShell = true;
					float Passage = GetShaftDistance(Shaft, Point, bShell);
					// Là où la grille de l'étage du dessus recouvre celle-ci, nos parois reculent derrière les siennes.
					if (bElevatorUp)
					{
						const float Overlap = PointZ - (Height + GBedrockThickness - Padding * TriangleSize);
						Passage -= 18.f * FMath::Clamp(Overlap / TriangleSize, 0.f, 1.f);
					}
					// Le puits traverse tout, même la roche incassable ; sa coque ne se creuse pas.
					Value = FMath::Min(Value, Passage);
					Fixed = FMath::Min(Fixed, Passage);
					if (bShell)
					{
						Fixed = FMath::Max(Fixed, FMath::Min(Passage, GShaftShell - Passage));
						// Le vide du puits compte aussi : sinon ses parois prendraient par endroits la couleur de la roche.
						bLining |= Passage < GShaftShell;
					}
				}
				const int32 Index = ToIndex(FIntVector(X, Y, Z));
				Solid[Index] = FMath::Clamp(Fixed, -Deep, Deep);
				Density[Index] = FMath::Clamp(FMath::Max(Value, Fixed), -Deep, Deep);
				if (Fixed > 0.f || bLining)
				{
					Contents[Index] = Bedrock;
				}
			}
		}
	});

	Outcrops.Reset();
	if (Seams.Num() > 0)
	{
		TraceVeins(Random);
	}
}

/** Tire la place des cœurs : un par côté, à des hauteurs différentes, puis le reste au plus large. */
void ASFCaveFloor::PlaceHearts(FRandomStream& Random)
{
	Hearts.Reset();
	const int32 Count = GetHeartCount();
	const int32 Sides = FMath::Min(Count, 4);
	const int32 Linked = GetLinkedCount();
	const float Margin = CavityRadius * (1.f + GCavityBulge) + BedrockGap;
	const float Growth = GetCaveRadius() / FirstRadius;

	// Une tranche de hauteur par cœur, mélangées : deux cœurs ne sont jamais à la même hauteur.
	TArray<int32> Bands;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Bands.Add(Index);
	}
	for (int32 Index = Count - 1; Index > 0; --Index)
	{
		Bands.Swap(Index, Random.RandRange(0, Index));
	}
	const float Lowest = FMath::Min(Margin, GetCaveHeight() * 0.5f);
	const float Highest = FMath::Max(GetCaveHeight() - Margin, GetCaveHeight() * 0.5f);

	const float FirstAngle = Random.FRandRange(0.f, UE_TWO_PI);
	// Ordre des côtés : les deux premiers, toujours reliés à la salle, sont face à face.
	const int32 Order[4] = { 0, 2, 1, 3 };
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Height = FMath::Lerp(Lowest, Highest, (Bands[Index] + Random.FRandRange(0.15f, 0.85f)) / Count);
		FVector Best = FVector::ZeroVector;
		float BestGap = -1.f;
		// Un cœur de côté garde son premier tirage valable ; un cœur ajouté prend le plus isolé de nombreux tirages.
		for (int32 Try = 0; Try < (Index < Sides ? 300 : 80) && (Index >= Sides || BestGap < 0.f); ++Try)
		{
			// Si l'ascenseur occupe ce côté, on cherche de plus en plus loin autour de lui.
			const float Spread = FMath::Min(0.4f + 0.01f * Try, UE_PI);
			const float Angle = Index < Sides
				? FirstAngle + (Sides == 4 ? Order[Index] : Index) * UE_TWO_PI / Sides + Random.FRandRange(-Spread, Spread)
				: Random.FRandRange(0.f, UE_TWO_PI);
			const float Farthest = GetOuterEdge(Angle) - Margin;
			const float Nearest = FMath::Min(FMath::Max(HeartMinDistance * Growth, GetCollarRadius() + Margin), Farthest);
			// Les cœurs reliés à la salle et les cœurs ajoutés sont loin : le filon a le temps de s'enrichir.
			const float Alpha = Index < Linked || Index >= Sides ? Random.FRandRange(0.55f, 1.f) : Random.FRandRange(0.f, 1.f);
			const FVector Place = OnCircle(Angle, FMath::Lerp(Nearest, Farthest, Alpha), Height);
			if (Try == 0)
			{
				Best = Place;
			}
			bool bBlocked = false;
			for (const FShaft& Shaft : Shafts)
			{
				bBlocked |= (FVector2D(Place) - Shaft.Axis).Size() < ElevatorHalfSize * UE_SQRT_2 + GShaftShell + Margin;
			}
			if (bBlocked)
			{
				continue;
			}
			float Gap = UE_BIG_NUMBER;
			for (const FVector& Other : Hearts)
			{
				Gap = FMath::Min(Gap, static_cast<float>((Other - Place).Size()));
			}
			// Un cœur de côté déplacé par l'ascenseur ne se colle pas à son voisin.
			if (Index < Sides && Try > 0 && Gap < CavityRadius * 3.f)
			{
				continue;
			}
			if (Gap > BestGap)
			{
				BestGap = Gap;
				Best = Place;
			}
		}
		Hearts.Add(Best);
	}
}

/** Ramène un point dans la roche creusable, hors de la salle. */
FVector ASFCaveFloor::KeepInRock(const FVector& Point) const
{
	const float Angle = AngleOf(Point);
	const float Farthest = GetOuterEdge(Angle) - 120.f;
	const float Nearest = FMath::Min(GetRoomEdge(Angle) + 250.f, Farthest);
	FVector Kept = OnCircle(Angle, FMath::Clamp(static_cast<float>(Point.Size2D()), Nearest, Farthest),
		FMath::Clamp(static_cast<float>(Point.Z), 80.f, GetCaveHeight() - 100.f));
	// Près de la salle, le filon passe sous le plafond incassable.
	if (Kept.Size2D() < GetCollarRadius() + 100.f)
	{
		Kept.Z = FMath::Min(Kept.Z, static_cast<double>(RimHeight) - 120.f);
	}
	for (const FShaft& Shaft : Shafts)
	{
		const FVector2D Away = FVector2D(Kept) - Shaft.Axis;
		if (Away.Size() < GetShaftClearance())
		{
			Kept = FVector(Shaft.Axis + Away.GetSafeNormal() * GetShaftClearance(), Kept.Z);
		}
	}
	return Kept;
}

/** Chemin sinueux entre deux points. */
TArray<FVector> ASFCaveFloor::MakePath(const FVector& Start, const FVector& End, FRandomStream& Random) const
{
	const FVector Along = (End - Start).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	const FVector Side = FVector::CrossProduct(Along, FVector::UpVector).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
	const FVector Up = FVector::CrossProduct(Side, Along);
	const float Length = (End - Start).Size();
	const float Wander = FMath::Min(Length * 0.16f, 260.f);
	const float PhaseA = Random.FRandRange(0.f, UE_TWO_PI);
	const float PhaseB = Random.FRandRange(0.f, UE_TWO_PI);
	const float WavesA = Random.FRandRange(5.f, 9.f);
	const float WavesB = Random.FRandRange(6.f, 11.f);
	const int32 Steps = FMath::Max(FMath::CeilToInt(Length / (TriangleSize * 0.8f)), 2);
	TArray<FVector> Path;
	for (int32 Step = 0; Step <= Steps; ++Step)
	{
		const float Alpha = static_cast<float>(Step) / Steps;
		const float Ends = FMath::Sin(Alpha * UE_PI);
		FVector Point = FMath::Lerp(Start, End, Alpha)
			+ (Side * FMath::Sin(Alpha * WavesA + PhaseA) + Up * FMath::Sin(Alpha * WavesB + PhaseB) * 0.8f) * Wander * Ends;
		for (const FShaft& Shaft : Shafts)
		{
			// Le filon contourne le puits toujours du même côté, sinon il serait coupé en deux.
			const FVector2D Direction = FVector2D(Along).GetSafeNormal();
			FVector2D Around(-Direction.Y, Direction.X);
			const FVector2D Middle = FVector2D(Start) + Direction * FVector2D::DotProduct(Shaft.Axis - FVector2D(Start), Direction);
			const FVector2D Shift = Middle - Shaft.Axis;
			if (FVector2D::DotProduct(Around, Shift) < 0.f)
			{
				Around = -Around;
			}
			const FVector2D Away = FVector2D(Point) - Shaft.Axis;
			const float Passed = FVector2D::DotProduct(Away, Direction);
			const float Clear = GetShaftClearance();
			if (FMath::Abs(Passed) < Clear)
			{
				const float Needed = FMath::Sqrt(FMath::Square(Clear) - FMath::Square(Passed));
				const float Current = FVector2D::DotProduct(Away, Around);
				if (Current < Needed && Shift.Size() < Clear + Wander)
				{
					Point += FVector(Around * (Needed - Current), 0.f);
				}
			}
		}
		// Les deux bouts restent exacts ; entre eux, le filon évite la salle et la roche incassable.
		Path.Add(FMath::Lerp(Point, KeepInRock(Point), FMath::Min(Ends * 2.5f, 1.f)));
	}
	return FillGaps(Path);
}

/** Comble les sauts d'un chemin, en tournant autour des puits d'ascenseur : un filon n'est jamais coupé. */
TArray<FVector> ASFCaveFloor::FillGaps(const TArray<FVector>& Path) const
{
	const float Step = TriangleSize * 1.5f;
	TArray<FVector> Full;
	for (const FVector& Point : Path)
	{
		const FVector Last = Full.Num() > 0 ? Full.Last() : Point;
		if ((Point - Last).Size() > Step)
		{
			// Puits entre les deux points : on passe d'un côté à l'autre en arc de cercle.
			const FShaft* Obstacle = nullptr;
			for (const FShaft& Shaft : Shafts)
			{
				if (FMath::PointDistToSegment(FVector(Shaft.Axis, 0.f), FVector(Last.X, Last.Y, 0.f), FVector(Point.X, Point.Y, 0.f)) < GetShaftClearance() - 1.f)
				{
					Obstacle = &Shaft;
				}
			}
			const FVector2D From = FVector2D(Last) - (Obstacle ? Obstacle->Axis : FVector2D::ZeroVector);
			const FVector2D To = FVector2D(Point) - (Obstacle ? Obstacle->Axis : FVector2D::ZeroVector);
			const float FromAngle = FMath::Atan2(From.Y, From.X);
			const float Sweep = FMath::FindDeltaAngleRadians(FromAngle, static_cast<float>(FMath::Atan2(To.Y, To.X)));
			const float Length = (Point - Last).Size() + (Obstacle ? FMath::Abs(Sweep) * FMath::Max(From.Size(), To.Size()) : 0.f);
			const int32 Count = FMath::CeilToInt(Length / Step);
			for (int32 Index = 1; Index < Count; ++Index)
			{
				const float Alpha = static_cast<float>(Index) / Count;
				FVector Between = FMath::Lerp(Last, Point, Alpha);
				if (Obstacle)
				{
					const float Angle = FromAngle + Sweep * Alpha;
					const FVector2D Around = Obstacle->Axis + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * FMath::Lerp(From.Size(), To.Size(), static_cast<double>(Alpha));
					Between = FVector(Around, Between.Z);
				}
				Full.Add(Between);
			}
		}
		Full.Add(Point);
	}
	return Full;
}

/** Branche au hasard partant d'un point. */
TArray<FVector> ASFCaveFloor::MakeBranch(const FVector& Start, FRandomStream& Random) const
{
	TArray<FVector> Path;
	FVector Point = Start;
	float Heading = Random.FRandRange(0.f, UE_TWO_PI);
	float Slope = Random.FRandRange(-0.6f, 0.6f);
	float Turn = 0.f;
	const float Step = TriangleSize * 0.8f;
	const int32 Steps = FMath::CeilToInt(Random.FRandRange(0.4f, 0.75f) * GetCaveRadius() / Step);
	for (int32 Index = 0; Index < Steps; ++Index)
	{
		Path.Add(Point);
		Turn = FMath::Clamp(Turn + Random.FRandRange(-0.03f, 0.03f), -0.1f, 0.1f);
		Heading += Turn;
		Slope = FMath::Clamp(Slope + Random.FRandRange(-0.08f, 0.08f), -0.7f, 0.7f);
		const FVector Wanted = Point + FVector(FMath::Cos(Heading), FMath::Sin(Heading), Slope).GetSafeNormal() * Step;
		const FVector Kept = KeepInRock(Wanted);
		if (!Kept.Equals(Wanted, 1.f))
		{
			// Au bord de la roche, la branche repart dans l'autre sens au lieu de longer la limite.
			if (FMath::Abs(Kept.Z - Wanted.Z) > 1.f)
			{
				Slope = -Slope;
			}
			else
			{
				Heading += 0.35f;
			}
		}
		// Le premier tronçon sort de la cavité : pas de correction brusque.
		Point = Kept;
	}
	return Path;
}

/** Change en minerai la roche le long d'un chemin. */
void ASFCaveFloor::PaintVein(const TArray<FVector>& Path, float StartRadius, float EndRadius, TArray<uint8>& PathOf, uint8 PathId)
{
	constexpr uint8 Crossed = 255;
	const FSFVeinSeam& Seam = Seams[0];
	for (int32 Step = 0; Step < Path.Num(); ++Step)
	{
		const float Radius = FMath::Lerp(StartRadius, EndRadius, static_cast<float>(Step) / FMath::Max(Path.Num() - 1, 1));
		const int32 Reach = FMath::CeilToInt(Radius * 1.3f / TriangleSize);
		const FIntVector Centre = ToSample(Path[Step]);
		for (int32 X = -Reach; X <= Reach; ++X)
		{
			for (int32 Y = -Reach; Y <= Reach; ++Y)
			{
				for (int32 Z = -Reach; Z <= Reach; ++Z)
				{
					const FIntVector Sample = Centre + FIntVector(X, Y, Z);
					if (!IsSample(Sample))
					{
						continue;
					}
					const int32 Index = ToIndex(Sample);
					if (Contents[Index] == Bedrock || PathOf[Index] == PathId || PathOf[Index] == Crossed)
					{
						continue;
					}
					const FVector Local = ToLocal(Sample);
					if ((Local - Path[Step]).Size() >= Radius * (0.95f + 0.35f * CaveLumps(Local, 110.f)))
					{
						continue;
					}
					if (PathOf[Index] != 0)
					{
						// Deux filons se croisent : une poche plus riche.
						PathOf[Index] = Crossed;
						SeamPurity[Index] = FMath::Min(SeamPurity[Index] + CrossingPurityBonus, 10.f);
						continue;
					}
					PathOf[Index] = PathId;
					Contents[Index] = FirstSeam;
					SeamPurity[Index] = FMath::Lerp(static_cast<float>(Seam.PurityStart), static_cast<float>(Seam.PurityEnd), GetRichness(Local, Hearts));
				}
			}
		}
	}
}

/** Retient le début d'un filon, du cœur jusque dans la roche : un fil de lumière le suivra. */
void ASFCaveFloor::AddThread(int32 HeartIndex, const TArray<FVector>& Path)
{
	// Le fil continue dans la roche : en creusant le filon, on le voit mener au cœur.
	const float Length = CavityRadius + 250.f;
	TArray<FVector> Start;
	for (const FVector& Point : Path)
	{
		Start.Add(Point);
		if ((Point - Path[0]).Size() > Length)
		{
			break;
		}
	}
	Threads[HeartIndex].Add(MoveTemp(Start));
}

/** Trace tous les filons. */
void ASFCaveFloor::TraceVeins(FRandomStream& Random)
{
	TArray<uint8> PathOf;
	PathOf.Init(0, Contents.Num());
	uint8 PathId = 1;
	Threads.Reset();
	Threads.SetNum(Hearts.Num());

	// 1. Les filons garantis : de leur cœur jusqu'au mur de la salle, à hauteur du joueur.
	TArray<TArray<FVector>> Mains;
	const int32 Linked = FMath::Min(GetLinkedCount(), Hearts.Num());
	for (int32 Index = 0; Index < Linked; ++Index)
	{
		float Turn = Random.FRandRange(0.3f, 0.6f) * (Random.FRand() < 0.5f ? -1.f : 1.f);
		const auto FreeOfDoors = [this](float Direction)
		{
			for (const FShaft& Shaft : Shafts)
			{
				if (FMath::Abs(FMath::FindDeltaAngleRadians(Direction, Shaft.Angle)) < 0.55f)
				{
					return false;
				}
			}
			return true;
		};
		// Le filon ne débouche jamais sur la porte de l'ascenseur.
		for (int32 Try = 0; Try < 12 && !FreeOfDoors(AngleOf(Hearts[Index]) + Turn); ++Try)
		{
			Turn = -Turn * (Try % 2 == 1 ? 1.2f : 1.f);
		}
		const float Angle = AngleOf(Hearts[Index]) + Turn;
		const FVector Outcrop = OnCircle(Angle, GetRoomEdge(Angle), Random.FRandRange(100.f, 170.f));
		Outcrops.Add(Outcrop);
		Mains.Add(MakePath(Hearts[Index], Outcrop, Random));
		AddThread(Index, Mains.Last());
		// Il continue un peu vers la salle : il affleure même si le relief du mur recule.
		const FVector Inward = FVector(-FMath::Cos(Angle), -FMath::Sin(Angle), 0.f);
		for (float Extra = 30.f; Extra <= 150.f; Extra += 30.f)
		{
			Mains.Last().Add(Outcrop + Inward * Extra);
		}
		PaintVein(Mains.Last(), VeinRadius * 1.2f, VeinRadius, PathOf, PathId++);
	}

	// 2. Les autres cœurs rejoignent un filon garanti : on peut toujours les trouver en suivant le minerai.
	for (int32 Index = Linked; Index < Hearts.Num(); ++Index)
	{
		FVector Meeting = Hearts[0];
		float Nearest = UE_BIG_NUMBER;
		const float Along = Random.FRandRange(0.35f, 0.75f);
		for (const TArray<FVector>& Main : Mains)
		{
			const FVector& Candidate = Main[FMath::RoundToInt(Along * (Main.Num() - 6))];
			// De préférence un filon du même côté de l'ascenseur.
			const float Distance = (Candidate - Hearts[Index]).Size() + (CrossesShaft(Hearts[Index], Candidate) ? 5000.f : 0.f);
			if (Distance < Nearest)
			{
				Nearest = Distance;
				Meeting = Candidate;
			}
		}
		const TArray<FVector> Path = MakePath(Hearts[Index], Meeting, Random);
		AddThread(Index, Path);
		PaintVein(Path, VeinRadius * 1.2f, VeinRadius, PathOf, PathId++);
	}

	// 3. Des branches au hasard : fausses pistes et croisements.
	for (int32 Index = 0; Index < Hearts.Num(); ++Index)
	{
		for (int32 Branch = 0; Branch < BranchesPerHeart; ++Branch)
		{
			const TArray<FVector> Path = MakeBranch(Hearts[Index], Random);
			AddThread(Index, Path);
			PaintVein(Path, VeinRadius, VeinRadius * 0.55f, PathOf, PathId++);
		}
	}

	// 4. Contrôle : un cœur resté à l'écart reçoit un nouveau filon vers un cœur déjà relié, ou vers la salle.
	for (int32 Try = 0; Try < 24; ++Try)
	{
		const TArray<bool> Reached = FindReachedHearts();
		const int32 Lost = Reached.Find(false);
		if (Lost == INDEX_NONE)
		{
			break;
		}
		TArray<FVector> Targets;
		for (int32 Index = 0; Index < Hearts.Num(); ++Index)
		{
			if (Reached[Index])
			{
				Targets.Add(Hearts[Index]);
			}
		}
		Targets.Append(Outcrops);
		// D'abord les trajets directs ; ensuite, n'importe lequel.
		const FVector From = Hearts[Lost];
		TArray<FVector> Direct = Targets.FilterByPredicate([this, &From](const FVector& Target)
		{
			return !CrossesShaft(From, Target);
		});
		const TArray<FVector>& Choices = Direct.Num() > 0 && Try < 12 ? Direct : Targets;
		PaintVein(MakePath(From, Choices[Random.RandRange(0, Choices.Num() - 1)], Random), VeinRadius * 1.2f, VeinRadius, PathOf, PathId++);
	}
}

/** Vrai si un trait droit entre deux points traverse un puits d'ascenseur. */
bool ASFCaveFloor::CrossesShaft(const FVector& From, const FVector& To) const
{
	for (const FShaft& Shaft : Shafts)
	{
		if (FMath::PointDistToSegment(FVector(Shaft.Axis, 0.f), FVector(From.X, From.Y, 0.f), FVector(To.X, To.Y, 0.f)) < GetShaftClearance())
		{
			return true;
		}
	}
	return false;
}

/** Contrôle : nombre de cœurs qu'on atteint depuis la salle en suivant seulement du minerai. */
int32 ASFCaveFloor::CountReachableHearts() const
{
	int32 Count = 0;
	for (const bool bReached : FindReachedHearts())
	{
		Count += bReached ? 1 : 0;
	}
	return Count;
}

/** Pour chaque cœur : peut-on l'atteindre depuis la salle en suivant seulement du minerai ? */
TArray<bool> ASFCaveFloor::FindReachedHearts() const
{
	TArray<bool> Seen;
	Seen.Init(false, Contents.Num());
	TArray<FIntVector> Front;
	for (const FVector& Outcrop : Outcrops)
	{
		const FIntVector Sample = ToSample(Outcrop);
		if (IsSample(Sample) && Contents[ToIndex(Sample)] >= FirstSeam)
		{
			Seen[ToIndex(Sample)] = true;
			Front.Add(Sample);
		}
	}
	while (Front.Num() > 0)
	{
		const FIntVector Sample = Front.Pop(EAllowShrinking::No);
		for (int32 Side = 0; Side < 6; ++Side)
		{
			FIntVector Next = Sample;
			Next[Side / 2] += Side % 2 == 0 ? 1 : -1;
			if (IsSample(Next) && !Seen[ToIndex(Next)] && Contents[ToIndex(Next)] >= FirstSeam)
			{
				Seen[ToIndex(Next)] = true;
				Front.Add(Next);
			}
		}
	}
	TArray<bool> Reached;
	for (const FVector& Heart : Hearts)
	{
		const int32 Index = GetNearestIndex(Heart);
		Reached.Add(Seen.IsValidIndex(Index) && Seen[Index]);
	}
	return Reached;
}
