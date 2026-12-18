#include "SFIronIngot.h"
#include "Components/StaticMeshComponent.h"

/** Event : le lingot de fer est agrandi à la construction. */
void ASFIronIngot::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	// Avec une ligne de DT_Ingots, la taille vient de la table.
	if (!IngotData.IsNull())
	{
		return;
	}
	if (UStaticMeshComponent* Mesh = GetItemMeshComponent())
	{
		Mesh->SetWorldScale3D(FVector(1.5f));
	}
}
