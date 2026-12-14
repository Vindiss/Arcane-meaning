// SpellForge - boutique (sf-05) : article physique.

#include "Shop/SFShopItem.h"
#include "Components/StaticMeshComponent.h"
#include "Core/SFCollision.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ASFShopItem::ASFShopItem()
{
	PrimaryActorTick.bCanEverTick = false;

	ItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ItemMesh"));
	SetRootComponent(ItemMesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		ItemMesh->SetStaticMesh(Cube.Object);
		ItemMesh->SetRelativeScale3D(FVector(0.3f));
	}
	ItemMesh->SetCollisionProfileName(SFCollision::Profile_Grabbable);
	ItemMesh->SetSimulatePhysics(true);
}

void ASFShopItem::InitializeItem(const FDataTableRowHandle& Handle, UStaticMesh* Mesh)
{
	RowHandle = Handle;
	if (Mesh)
	{
		ItemMesh->SetStaticMesh(Mesh);
		ItemMesh->SetRelativeScale3D(FVector::OneVector);
	}
}

void ASFShopItem::ResetTo(const FVector& Location)
{
	SetActorLocationAndRotation(Location, FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics);
	if (ItemMesh->IsSimulatingPhysics())
	{
		ItemMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
		ItemMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	}
}

bool ASFShopItem::CanBeGrabbed_Implementation() const
{
	return !Holder.IsValid();
}

void ASFShopItem::OnGrabbed_Implementation(AActor* Grabber)
{
	Holder = Grabber;
}

void ASFShopItem::OnGrabReleased_Implementation(FVector Velocity)
{
	Holder.Reset();
}
