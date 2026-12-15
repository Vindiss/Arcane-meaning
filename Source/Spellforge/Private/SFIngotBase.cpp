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
