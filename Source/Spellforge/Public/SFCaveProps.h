// Reconnaît les décors destructibles des grottes à partir du nom de leur mesh.
#pragma once

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"

/** Nom du mesh d'un StaticMeshActor posé dans le niveau, vide pour tout autre acteur. */
inline FString SFCavePropMeshName(const AActor* Actor)
{
	const AStaticMeshActor* Prop = Cast<AStaticMeshActor>(Actor);
	const UStaticMeshComponent* Component = Prop ? Prop->GetStaticMeshComponent() : nullptr;
	const UStaticMesh* Mesh = Component ? Component->GetStaticMesh() : nullptr;
	return Mesh ? Mesh->GetName() : FString();
}

/** Rochers (toutes tailles) et stalagmites : détruits par la dynamite. */
inline bool SFIsBlastableProp(const AActor* Actor)
{
	const FString Name = SFCavePropMeshName(Actor);
	return Name.StartsWith(TEXT("SM_Rock_")) || Name.StartsWith(TEXT("SM_Stalagmite_"));
}

/** Champignons : détruits à la pioche. */
inline bool SFIsMushroomProp(const AActor* Actor)
{
	return SFCavePropMeshName(Actor).StartsWith(TEXT("SM_Mushroom_"));
}
