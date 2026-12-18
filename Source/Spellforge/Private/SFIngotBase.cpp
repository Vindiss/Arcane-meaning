#include "SFIngotBase.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

/** Event : le lingot apparaît chaud. */
void ASFIngotBase::BeginPlay()
{
	Super::BeginPlay();
	bEquippable = false;
	bHot = true;
	NewValue = 0.f;
	InitializeHeatOverlay();
}

/** Event : refroidissement et lueur. */
void ASFIngotBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bHot)
	{
		CoolTime += DeltaSeconds;
		if (CurrentHeat >= 0.f)
		{
			if (CoolTime >= 2.f)
			{
				CurrentHeat -= 1.f;
				CoolTime = 0.f;
			}
		}
		else
		{
			bHot = false;
		}
	}
	else
	{
		NewValue = FinalVal;
	}
	UpdateHeatOverlay(DeltaSeconds);
}

/** Donne au lingot la pureté du minerai : ajuste sa valeur et sa taille. */
void ASFIngotBase::SetPurity(int32 NewPurity)
{
	Purity = FMath::Clamp(NewPurity, 0, 10);
	// Deux segments autour de 5, qui reste la référence (multiplicateur 1).
	const auto Scale = [this](float AtZero, float AtMax)
	{
		return Purity < 5 ? FMath::Lerp(AtZero, 1.f, Purity / 5.f) : FMath::Lerp(1.f, AtMax, (Purity - 5) / 5.f);
	};
	// La valeur repart toujours de celle de la classe, pour ne pas se cumuler.
	FinalVal = GetClass()->GetDefaultObject<ASFIngotBase>()->FinalVal * Scale(ValueAtPurityZero, ValueAtPurityMax);
	const float Size = FMath::Max(Scale(SizeAtPurityZero, SizeAtPurityMax), 0.1f);
	SetActorScale3D(GetActorScale3D() * (Size / AppliedSize));
	AppliedSize = Size;
}

/** Crée la lueur de chaleur. */
void ASFIngotBase::InitializeHeatOverlay()
{
	UStaticMeshComponent* Mesh = GetItemMeshComponent();
	if (!Mesh || !HeatMaterial)
	{
		return;
	}
	HeatOverlay = UMaterialInstanceDynamic::Create(HeatMaterial, this);
	Mesh->SetForceDisableNanite(true);
	Mesh->SetOverlayMaterial(HeatOverlay);
}

/** Mémorise la chaleur de départ pour la lueur. */
void ASFIngotBase::CaptureSmeltingHeat()
{
	StartingVisualHeat = FMath::Max(CurrentHeat, 1.f);
	DisplayedHeat = FMath::Clamp(CurrentHeat / StartingVisualHeat, 0.f, 1.f);
	if (HeatOverlay)
	{
		HeatOverlay->SetScalarParameterValue(TEXT("Heat"), DisplayedHeat);
	}
}

/** Fait évoluer la lueur vers la chaleur actuelle. */
void ASFIngotBase::UpdateHeatOverlay(float DeltaTime)
{
	if (!HeatOverlay)
	{
		return;
	}
	const float Target = (bHot && StartingVisualHeat > 0.f) ? FMath::Clamp(CurrentHeat / StartingVisualHeat, 0.f, 1.f) : 0.f;
	const float Next = FMath::FInterpTo(DisplayedHeat, Target, FMath::Min(DeltaTime, 0.05f), 3.5f);
	if (Next != DisplayedHeat)
	{
		DisplayedHeat = Next;
		HeatOverlay->SetScalarParameterValue(TEXT("Heat"), DisplayedHeat);
	}
}
