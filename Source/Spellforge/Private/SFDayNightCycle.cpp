#include "SFDayNightCycle.h"
#include "SFMineFloor.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/LightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Engine/Light.h"
#include "EngineUtils.h"

namespace
{
	/** Montée progressive de 0 (en dessous de Low) à 1 (au-dessus de High). */
	float Ramp(float Value, float Low, float High)
	{
		const float T = FMath::Clamp((Value - Low) / (High - Low), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}
}

ASFDayNightCycle::ASFDayNightCycle()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(Root);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetAtmosphereSunLight(true);
	Sun->SetAtmosphereSunLightIndex(0);
	Sun->SetIntensity(SunIntensity);
	// Réservé au ciel : la lumière du soleil dans la grotte vient de Beam.
	Sun->bAffectsWorld = false;

	Moon =CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Moon"));
	Moon->SetupAttachment(Root);
	Moon->SetMobility(EComponentMobility::Movable);
	Moon->SetAtmosphereSunLight(true);
	Moon->SetAtmosphereSunLightIndex(1);
	Moon->SetLightColor(FLinearColor(0.55f, 0.7f, 1.f));
	Moon->SetIntensity(MoonIntensity);
	Moon->bAffectsWorld = false;

	// Posé juste sous l'orifice du puits (l'acteur est à la surface, le haut du puits est un peu en dessous).
	WellLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("WellLight"));
	WellLight->SetupAttachment(Root);
	WellLight->SetRelativeLocation(FVector(0.f, 0.f, -70.f));
	WellLight->SetMobility(EComponentMobility::Movable);
	WellLight->SetCastShadows(true);
	WellLight->SetUseInverseSquaredFalloff(false);
	WellLight->SetLightFalloffExponent(2.f);
	WellLight->SetSourceRadius(0.f);
	WellLight->SetVolumetricScatteringIntensity(1.f);

	// Le haut de la planète est à la position de l'acteur : tout ce qui est dessous est « sous terre ».
	Atmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("Atmosphere"));
	Atmosphere->SetupAttachment(Root);
	Atmosphere->TransformMode = ESkyAtmosphereTransformMode::PlanetTopAtComponentTransform;
	// Dans la grotte on ne doit voir que le ciel par le puits, sans voile atmosphérique sur la roche.
	Atmosphere->AerialPerspectiveStartDepth = 1000.f;

	const auto MakeMesh = [this, Root](const TCHAR* Name)
	{
		UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Mesh->SetupAttachment(Root);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->SetCastShadow(false);
		Mesh->bAffectDistanceFieldLighting = false;
		Mesh->bAffectDynamicIndirectLighting = false;
		Mesh->bVisibleInRayTracing = false;
		return Mesh;
	};
	SkyDome = MakeMesh(TEXT("SkyDome"));
	GodRays = MakeMesh(TEXT("GodRays"));
	// Le ciel est derrière tout le reste ; son matériau ignore la brume, qui le cacherait.
	SkyDome->SetTranslucentSortPriority(-10);
	// Dessinés avant la brume du puits.
	GodRays->SetTranslucentSortPriority(-1);

	// Pas de lumière du ciel : elle traversait les murs et éclairait toute la grotte. Ce sont les spots
	// « SF.Daylight » qui apportent la lumière naturelle dans les étages.
}

void ASFDayNightCycle::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// Un petit disque donne des bords d'ombre nets : un grand disque fait apparaître du bruit.
	Sun->LightSourceAngle = SourceAngle;
	Moon->LightSourceAngle = SourceAngle;
	SkyDome->SetStaticMesh(SkyMesh);
	SkyDome->SetMaterial(0, SkyMaterial);
	GodRays->SetStaticMesh(GodRayMesh);
	GodRays->SetMaterial(0, GodRayMaterial);
	GodRays->SetRelativeLocation(FVector(0.f, 0.f, -GodRayPivotDepth));
	ApplyTime();
}

void ASFDayNightCycle::BeginPlay()
{
	Super::BeginPlay();

	// Mémorise l'éclairage de base de chaque lumière du niveau pilotée par le cycle.
	for (TActorIterator<ALight> It(GetWorld()); It; ++It)
	{
		ULightComponent* Component = It->GetLightComponent();
		if (Component && It->ActorHasTag(DaylightTag))
		{
			FDaylightLight& Entry = DaylightLights.AddDefaulted_GetRef();
			Entry.Light = Component;
			Entry.BaseIntensity = Component->Intensity;
			Entry.BaseColor = Component->GetLightColor();
			Entry.FloorScale = GetFloorScale(It->GetActorLocation());
		}
	}
	ApplyTime();
}

void ASFDayNightCycle::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bAutoAdvance)
	{
		TimeOfDay = FMath::Fmod(TimeOfDay + DeltaSeconds * 24.f / FMath::Max(DayLengthSeconds, 1.f), 24.f);
	}
	ApplyTime();
}

void ASFDayNightCycle::SetTimeOfDay(float NewTime)
{
	TimeOfDay = FMath::Fmod(FMath::Max(NewTime, 0.f), 24.f);
	ApplyTime();
}

void ASFDayNightCycle::ApplyTime()
{
	// Le soleil suit un cercle qui passe près du zénith à midi, incliné de NoonTilt.
	const float EastRad = FMath::DegreesToRadians(EastYaw);
	const FVector East(FMath::Cos(EastRad), FMath::Sin(EastRad), 0.f);
	const float HourAngle = FMath::DegreesToRadians((TimeOfDay - 12.f) * 15.f);
	FVector ToSun = FVector::UpVector * FMath::Cos(HourAngle) + East * FMath::Sin(HourAngle);
	ToSun = ToSun.RotateAngleAxis(NoonTilt, East).GetSafeNormal();
	// La lune est en face du soleil, un peu décalée.
	const FVector ToMoon = (-ToSun).RotateAngleAxis(20.f, FVector::UpVector).GetSafeNormal();

	const float SunAlpha = Ramp(ToSun.Z, -0.03f, 0.08f);
	const float MoonAlpha = Ramp(ToMoon.Z, -0.03f, 0.08f) * (1.f - SunAlpha);
	Daylight = Ramp(ToSun.Z, -0.05f, 0.5f);
	Moonlight = MoonAlpha;

	Sun->SetWorldRotation((-ToSun).Rotation());
	Sun->SetIntensity(SunIntensity * SunAlpha);
	Sun->SetVisibility(SunAlpha > 0.001f);
	Moon->SetWorldRotation((-ToMoon).Rotation());
	Moon->SetIntensity(MoonIntensity * MoonAlpha);
	Moon->SetVisibility(MoonAlpha > 0.001f);

	// Le spot du puits suit l'astre visible : il pointe à l'opposé du soleil (de la lune la nuit), mais reste
	// assez vertical pour entrer dans le puits. Sa couleur passe de l'orange (aube, crépuscule) au blanc bleuté
	// (plein jour), puis au bleu de la lune la nuit.
	const bool bSunUp = ToSun.Z > -0.05f;
	const FVector ToStar = bSunUp ? ToSun : ToMoon;
	const float ZenithAngle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(ToStar.Z, -1.f, 1.f)));
	const float Tilt = FMath::DegreesToRadians(FMath::Min(ZenithAngle, WellMaxTilt));
	FVector Horizontal(-ToStar.X, -ToStar.Y, 0.f);
	Horizontal = Horizontal.GetSafeNormal();
	const FVector Aim = (FVector::DownVector * FMath::Cos(Tilt) + Horizontal * FMath::Sin(Tilt)).GetSafeNormal();
	WellLight->SetWorldRotation(Aim.Rotation());

	const float Level = FMath::Clamp(Daylight + (1.f - Daylight) * NightLevel * Moonlight, 0.f, 1.f);
	const FLinearColor DawnColor(1.f, 0.55f, 0.28f);
	const FLinearColor DayColor(0.85f, 0.93f, 1.f);
	const FLinearColor MoonColor(0.5f, 0.65f, 1.f);
	const FLinearColor SunColor = FMath::Lerp(DawnColor, DayColor, Ramp(ToSun.Z, 0.05f, 0.5f));
	WellLight->SetLightColor(FMath::Lerp(MoonColor, SunColor, Daylight));
	WellLight->SetIntensity(WellIntensity * Level);
	WellLight->SetVisibility(Level > 0.001f);
	WellLight->SetAttenuationRadius(WellRange);
	WellLight->SetOuterConeAngle(WellConeAngle);
	WellLight->SetInnerConeAngle(WellConeAngle * 0.5f);
	WellLight->SetVolumetricScatteringIntensity(WellScattering);

	if (SkyMesh)
	{
		// Aube et crépuscule : le soleil est près de l'horizon.
		const float Dawn = Ramp(ToSun.Z, -0.2f, 0.f) * (1.f - Ramp(ToSun.Z, 0.1f, 0.45f));
		const float Values[] = { Daylight, Dawn, MoonAlpha, static_cast<float>(ToSun.X), static_cast<float>(ToSun.Y),
			static_cast<float>(ToSun.Z), static_cast<float>(ToMoon.X), static_cast<float>(ToMoon.Y), static_cast<float>(ToMoon.Z) };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Values); ++Index)
		{
			SkyDome->SetCustomPrimitiveDataFloat(Index, Values[Index]);
		}
	}
	if (GodRayMesh)
	{
		const float RayTilt = FMath::DegreesToRadians(FMath::Min(ZenithAngle, GodRayMaxTilt));
		const FVector RayDown = (FVector::DownVector * FMath::Cos(RayTilt) + Horizontal * FMath::Sin(RayTilt)).GetSafeNormal();
		GodRays->SetWorldRotation(FQuat::FindBetweenNormals(FVector::DownVector, RayDown));
		const FLinearColor RayColor = WellLight->GetLightColor() * (GodRayIntensity * Level);
		GodRays->SetCustomPrimitiveDataVector3(0, FVector(RayColor.R, RayColor.G, RayColor.B));
		GodRays->SetVisibility(Level > 0.001f);
	}

	if (GetWorld() && GetWorld()->IsGameWorld())
	{
		ApplyDaylightLights();
	}
}

void ASFDayNightCycle::ApplyDaylightLights()
{
	const float Level = FMath::Clamp(Daylight + (1.f - Daylight) * NightLevel * Moonlight, 0.f, 1.f);
	const FLinearColor Tint = FMath::Lerp(NightTint, FLinearColor::White, Daylight);
	for (const FDaylightLight& Entry : DaylightLights)
	{
		if (ULightComponent* Light = Entry.Light.Get())
		{
			Light->SetIntensity(Entry.BaseIntensity * Level * Entry.FloorScale);
			Light->SetLightColor(Entry.BaseColor * Tint);
			Light->SetVisibility(Level * Entry.FloorScale > 0.001f);
		}
	}
}

float ASFDayNightCycle::GetFloorScale(const FVector& Location) const
{
	int32 FloorIndex = 0;
	for (TActorIterator<ASFMineFloor> It(GetWorld()); It; ++It)
	{
		if (It->ContainsLocation(Location))
		{
			FloorIndex = FMath::Max(FloorIndex, It->FloorIndex);
		}
	}
	return FMath::Pow(FloorDaylightFalloff, static_cast<float>(FloorIndex));
}

float ASFDayNightCycle::GetDaylightAt(const FVector& Location) const
{
	return Daylight * GetFloorScale(Location);
}
