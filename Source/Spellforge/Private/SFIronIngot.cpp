#include "SFIronIngot.h"
#include "Components/StaticMeshComponent.h"

/** Event : le lingot de fer est agrandi à la construction. */
void ASFIronIngot::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (UStaticMeshComponent* Mesh = GetItemMeshComponent())
	{
		Mesh->SetWorldScale3D(FVector(1.5f));
	}
}
