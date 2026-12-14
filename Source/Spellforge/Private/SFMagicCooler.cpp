#include "SFMagicCooler.h"
#include "SFComponentUtils.h"
#include "SFIngotBase.h"
#include "Components/ShapeComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

/** Event : crée les matériaux dynamiques et branche la zone de refroidissement. */
void ASFMagicCooler::BeginPlay()
{
	Super::BeginPlay();
	bEquippable = false;
	LocationOffset = FVector::ZeroVector;
	if (UPrimitiveComponent* Water = SFFindComponent<UPrimitiveComponent>(this, TEXT("Water")))
	{
		WaterMID = Water->CreateDynamicMaterialInstance(0);
	}
	if (UStaticMeshComponent* Mesh = GetItemMeshComponent())
	{
		RuneMID = Mesh->CreateDynamicMaterialInstance(3);
	}
	if (UShapeComponent* Cooling = SFFindComponent<UShapeComponent>(this, TEXT("Cooling")))
	{
		Cooling->OnComponentBeginOverlap.AddUniqueDynamic(this, &ASFMagicCooler::OnWaterBeginOverlap);
	}
}

/** Event : runes et refroidissement des lingots présents. */
void ASFMagicCooler::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateRunes();

	const UPrimitiveComponent* Cooling = SFFindComponent<UPrimitiveComponent>(this, TEXT("Cooling"));
	if (!bIsActive || !Cooling)
	{
		return;
	}
	TArray<AActor*> Ingots;
	Cooling->GetOverlappingActors(Ingots, ASFIngotBase::StaticClass());
	for (AActor* Actor : Ingots)
	{
		ASFIngotBase* Ingot = Cast<ASFIngotBase>(Actor);
		if (!Ingot || !Ingot->bHot)
		{
			continue;
		}
		Ingot->CurrentHeat -= CoolingPower * DeltaSeconds;
		if (Ingot->CurrentHeat < 10.f)
		{
			Ingot->bHot = false;
		}
		else if (FMath::FRand() < DeltaSeconds * 8.f)
		{
			Quench(Ingot);
		}
	}
}

/** Ajoute une onde sur l'eau à la position de la cible. */
void ASFMagicCooler::AddRipple(const AActor* Target, float Strength)
{
	const USceneComponent* Water = SFFindComponent<USceneComponent>(this, TEXT("Water"));
	if (!Water || !WaterMID || !Target)
	{
		return;
	}
	const FVector Local = Water->GetComponentTransform().InverseTransformPosition(Target->GetActorLocation());
	const FName Parameter(*FString::Printf(TEXT("Ripple%d"), RippleIndex));
	WaterMID->SetVectorParameterValue(Parameter,
		FLinearColor(Local.X, Local.Y, GetWorld()->GetTimeSeconds(), Strength));
	RippleIndex = (RippleIndex + 1) % 4;
	UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, SplashFX,
		Water->GetComponentTransform().TransformPosition(FVector(Local.X, Local.Y, 2.f)));
}

/** Onde dont la force dépend de la vitesse de l'objet. */
void ASFMagicCooler::SplashFrom(const AActor* Other)
{
	if (Other)
	{
		AddRipple(Other, FMath::GetMappedRangeValueClamped(FVector2D(0.f, 400.f), FVector2D(0.5f, 1.4f),
			Other->GetVelocity().Size()));
	}
}

/** Vapeur au-dessus du lingot. */
void ASFMagicCooler::Quench(const AActor* Ingot)
{
	const USceneComponent* Water = SFFindComponent<USceneComponent>(this, TEXT("Water"));
	if (!Water || !Ingot)
	{
		return;
	}
	FVector Origin;
	FVector Extent;
	Ingot->GetActorBounds(false, Origin, Extent);
	const FVector Point = FMath::RandPointInBox(FBox(Origin - Extent, Origin + Extent));
	UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, SteamFX,
		FVector(Point.X, Point.Y, Water->GetComponentLocation().Z));
}

/** Allume ou éteint les runes. */
void ASFMagicCooler::UpdateRunes()
{
	if (bIsActive == bRunesLit)
	{
		return;
	}
	bRunesLit = bIsActive;
	if (RuneMID)
	{
		RuneMID->SetScalarParameterValue(TEXT("GlowStrength"), bIsActive ? 5.f : 0.35f);
		RuneMID->SetScalarParameterValue(TEXT("PulseAmount"), bIsActive ? 2.f : 0.f);
	}
}

/** Event : un objet entre dans l'eau. */
void ASFMagicCooler::OnWaterBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (OtherActor && OtherActor->GetRootComponent() == OtherComp)
	{
		SplashFrom(OtherActor);
	}
}
