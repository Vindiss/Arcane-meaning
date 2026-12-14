// SpellForge - plaques de construction (sf-06).

#include "Building/SFPlate.h"

#include "Components/StaticMeshComponent.h"

ASFPlate::ASFPlate()
{
	bBlocksWind = true;
}

void ASFPlate::OnConstruction(const FTransform& Transform)
{
	// Le mesh attendu est un cube de 100 cm : l'échelle donne directement la taille en mètres.
	GetMesh()->SetWorldScale3D(FVector(SizeInMeters, SizeInMeters, Thickness / 100.f));
	Super::OnConstruction(Transform);
}

float ASFPlate::GetDesiredMass() const
{
	return MassPerSquareMeter * SizeInMeters * SizeInMeters;
}
