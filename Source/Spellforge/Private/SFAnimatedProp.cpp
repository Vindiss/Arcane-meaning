#include "SFAnimatedProp.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Materials/MaterialInstanceDynamic.h"

/** Crée les composants : racine, mesh, lumière et zone de contact. */
ASFAnimatedProp::ASFAnimatedProp()
{
	PrimaryActorTick.bCanEverTick = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Root);
	Mesh->SetMobility(EComponentMobility::Movable);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Mesh);
	Light->SetCastShadows(false);
	Light->SetVisibility(false);

	StepZone = CreateDefaultSubobject<UBoxComponent>(TEXT("StepZone"));
	StepZone->SetupAttachment(Root);
	StepZone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

/** Event : mémorise la pose de repos, prépare les matériaux et la zone de contact. */
void ASFAnimatedProp::BeginPlay()
{
	Super::BeginPlay();

	RestTransform = Mesh->GetRelativeTransform();
	LightBaseIntensity = Light->Intensity;

	const FVector Location = GetActorLocation();
	if (WaveLength > 0.f)
	{
		Phase = -UE_TWO_PI * static_cast<float>((Location.X + Location.Y) / WaveLength);
	}
	else if (bRandomPhase)
	{
		Phase = FMath::FRandRange(0.f, UE_TWO_PI);
	}

	CreateGlowMaterials();
	SetupStepZone();
}

/** Event : avance les animations à chaque image. */
void ASFAnimatedProp::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bAnimationEnabled)
	{
		return;
	}

	if (SquashTime >= 0.f)
	{
		SquashTime += DeltaSeconds;
		// Au-delà de ce seuil le rebond n'est plus visible : retour au repos.
		if (SquashTime * SquashDamping > 5.f)
		{
			SquashTime = -1.f;
			Mesh->SetRelativeTransform(RestTransform);
		}
	}

	if (bOnlyWhenVisible && !WasRecentlyRendered(0.25f))
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();
	ApplyMotion(Time);
	ApplyGlow(Time);
}

/** Active ou fige toutes les animations du décor. */
void ASFAnimatedProp::SetAnimationEnabled(bool bEnabled)
{
	bAnimationEnabled = bEnabled;
}

/** Lance le rebond d'écrasement. */
void ASFAnimatedProp::PlayStepReaction()
{
	SquashTime = 0.f;
	OnStepReaction();
}

/** Event : un personnage entre dans la zone de contact. */
void ASFAnimatedProp::OnStepZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (Cast<APawn>(OtherActor))
	{
		PlayStepReaction();
	}
}

/** Calcule la position, la rotation et l'échelle du mesh à l'instant donné. */
void ASFAnimatedProp::ApplyMotion(float Time)
{
	const bool bMoves = FloatAmplitude > 0.f || SpinSpeed != 0.f || SwayAngle > 0.f
		|| BreathAmount > 0.f || SquashTime >= 0.f;
	if (!bMoves)
	{
		return;
	}

	FVector Position = RestTransform.GetLocation();
	Position.Z += FloatAmplitude * FMath::Sin(UE_TWO_PI * Time / FloatPeriod + Phase);

	const float SwayTime = UE_TWO_PI * Time / SwayPeriod + Phase;
	const float Yaw = FMath::Fmod(SpinSpeed * Time + FMath::RadiansToDegrees(Phase), 360.f);
	const FRotator Offset(SwayAngle * FMath::Sin(SwayTime), SpinSpeed != 0.f ? Yaw : 0.f,
		SwayAngle * FMath::Cos(SwayTime * 0.8f));

	FVector Scale = RestTransform.GetScale3D();
	float Vertical = BreathAmount * FMath::Sin(UE_TWO_PI * Time / BreathPeriod + Phase);
	if (SquashTime >= 0.f)
	{
		Vertical -= SquashAmount * FMath::Exp(-SquashDamping * SquashTime)
			* FMath::Sin(UE_TWO_PI * SquashFrequency * SquashTime);
	}
	// Le volume reste à peu près constant : les côtés compensent la hauteur.
	Scale.Z *= 1.f + Vertical;
	Scale.X *= 1.f - 0.5f * Vertical;
	Scale.Y *= 1.f - 0.5f * Vertical;

	Mesh->SetRelativeTransform(FTransform(Offset.Quaternion() * RestTransform.GetRotation(), Position, Scale));
}

/** Applique la pulsation aux matériaux lumineux et à la lumière. */
void ASFAnimatedProp::ApplyGlow(float Time)
{
	if (GlowPulseAmount <= 0.f && FlickerAmount <= 0.f)
	{
		return;
	}

	const float Pulse = GlowPulseAmount * FMath::Sin(UE_TWO_PI * Time / GlowPeriod + Phase);
	const float Flicker = FlickerAmount * FMath::PerlinNoise1D(Time * FlickerSpeed + Phase * 10.f);
	const float Factor = FMath::Max(0.f, 1.f + Pulse + Flicker);

	for (int32 Index = 0; Index < GlowMaterials.Num(); ++Index)
	{
		GlowMaterials[Index]->SetScalarParameterValue(GlowParameterName, GlowBaseValues[Index] * Factor);
	}
	if (Light->IsVisible())
	{
		Light->SetIntensity(LightBaseIntensity * Factor);
	}
}

/** Prépare les matériaux dynamiques des emplacements lumineux. */
void ASFAnimatedProp::CreateGlowMaterials()
{
	GlowMaterials.Reset();
	GlowBaseValues.Reset();
	if (GlowPulseAmount <= 0.f && FlickerAmount <= 0.f)
	{
		return;
	}

	for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
	{
		float BaseValue = 0.f;
		const UMaterialInterface* Material = Mesh->GetMaterial(Slot);
		if (Material && Material->GetScalarParameterValue(FHashedMaterialParameterInfo(GlowParameterName), BaseValue))
		{
			GlowMaterials.Add(Mesh->CreateDynamicMaterialInstance(Slot));
			GlowBaseValues.Add(BaseValue);
		}
	}
}

/** Ajuste la zone de contact à la taille du mesh. */
void ASFAnimatedProp::SetupStepZone()
{
	if (!bReactToStep || !Mesh->GetStaticMesh())
	{
		return;
	}

	const FBox Bounds = Mesh->GetStaticMesh()->GetBoundingBox().TransformBy(RestTransform);
	const FVector Margin(0.f, 0.f, 30.f);
	StepZone->SetBoxExtent(Bounds.GetExtent() * FVector(0.85f, 0.85f, 1.f) + Margin);
	StepZone->SetRelativeLocation(Bounds.GetCenter() + Margin);
	StepZone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	StepZone->SetCollisionResponseToAllChannels(ECR_Ignore);
	StepZone->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	StepZone->OnComponentBeginOverlap.AddDynamic(this, &ASFAnimatedProp::OnStepZoneBeginOverlap);
}
