#include "SFItemBase.h"
#include "SFComponentUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/StaticMesh.h"

/** Active le Tick pour les objets qui en ont besoin. */
ASFItemBase::ASFItemBase()
{
	PrimaryActorTick.bCanEverTick = true;
}

/** Renvoie le composant mesh « StaticMesh » du Blueprint. */
UStaticMeshComponent* ASFItemBase::GetItemMeshComponent() const
{
	if (!CachedMesh.IsValid())
	{
		CachedMesh = SFFindComponent<UStaticMeshComponent>(this, TEXT("StaticMesh"));
	}
	return CachedMesh.Get();
}

/** Allume le contour de l'objet visé. */
void ASFItemBase::OutlineStart()
{
	if (UStaticMeshComponent* Mesh = GetItemMeshComponent())
	{
		Mesh->SetRenderCustomDepth(true);
	}
}

/** Éteint le contour de l'objet visé. */
void ASFItemBase::OutlineEnd()
{
	if (UStaticMeshComponent* Mesh = GetItemMeshComponent())
	{
		Mesh->SetRenderCustomDepth(false);
	}
}

/** Event : lancé par le joueur, ajoute une vitesse dans la direction de la caméra. */
void ASFItemBase::ThrowObject(float ThrowForce)
{
	const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	UStaticMeshComponent* Mesh = GetItemMeshComponent();
	if (Camera && Mesh)
	{
		Mesh->SetPhysicsLinearVelocity(Camera->GetCameraRotation().Vector() * ThrowForce, true);
	}
}
