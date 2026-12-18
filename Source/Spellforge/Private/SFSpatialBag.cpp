#include "SFSpatialBag.h"
#include "SFCharacter.h"
#include "SFDynamite.h"
#include "SFSpatialRift.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

/** Range l'objet visé dans le sac. */
void ASFSpatialBag::SecondaryUse()
{
	ASFCharacter* Player = Cast<ASFCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	ASFItemBase* Item = Player ? Cast<ASFItemBase>(Player->LookHit.GetActor()) : nullptr;
	if (!Item || Item == this)
	{
		return;
	}
	// Une dynamite allumée exploserait à l'intérieur du sac.
	const ASFDynamite* Dynamite = Cast<ASFDynamite>(Item);
	if (Dynamite && Dynamite->bLit)
	{
		return;
	}
	if (StoredItems.Num() >= InventorySize)
	{
		UKismetSystemLibrary::PrintString(this, TEXT("Spatial Bag is full"));
		return;
	}
	StoredItems.Add(Item);
	SpawnRift(Item, 1.f);
	Item->SetActorHiddenInGame(true);
	Item->SetActorEnableCollision(false);
	Item->SetActorTickEnabled(false);
	if (UStaticMeshComponent* Mesh = Item->GetItemMeshComponent())
	{
		Mesh->SetSimulatePhysics(false);
	}
	UKismetSystemLibrary::PrintString(this, TEXT("Spatial Bag: item stored"));
}

/** Sort le dernier objet rangé devant le joueur. */
void ASFSpatialBag::PrimaryUse()
{
	if (StoredItems.Num() == 0)
	{
		UKismetSystemLibrary::PrintString(this, TEXT("Spatial Bag is empty"));
		return;
	}
	const ASFCharacter* Player = Cast<ASFCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	ReleasingItem = StoredItems.Pop();
	if (!IsValid(ReleasingItem) || !Player)
	{
		return;
	}
	ReleasingItem->SetActorRotation(FRotator(0.f, ReleasingItem->GetActorRotation().Yaw, 0.f), ETeleportType::TeleportPhysics);

	FVector Location;
	if (!FindReleaseSpot(Player, Location))
	{
		StoredItems.Add(ReleasingItem);
		UKismetSystemLibrary::PrintString(this, TEXT("Spatial Bag: not enough room to release here"));
		return;
	}
	ReleasingItem->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
	ReleasingItem->SetActorHiddenInGame(false);
	ReleasingItem->SetActorEnableCollision(true);
	ReleasingItem->SetActorTickEnabled(true);
	if (UStaticMeshComponent* Mesh = ReleasingItem->GetItemMeshComponent())
	{
		Mesh->SetSimulatePhysics(true);
		Mesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
		Mesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	}
	SpawnRift(ReleasingItem, -1.f);
	UKismetSystemLibrary::PrintString(this, TEXT("Spatial Bag: item released"));
}

/** Ouvre une spirale à l'emplacement de l'objet, à sa taille. */
void ASFSpatialBag::SpawnRift(const ASFItemBase* Item, float SpinDirection) const
{
	const UStaticMeshComponent* Mesh = Item->GetItemMeshComponent();
	if (!Mesh || !RiftMaterial)
	{
		return;
	}
	const FBoxSphereBounds Bounds = Mesh->Bounds;
	// Avancée vers la caméra pour que l'objet ne cache pas la spirale.
	FVector Location = Bounds.Origin;
	if (const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		const FVector ToCamera = Camera->GetCameraLocation() - Location;
		Location += ToCamera.GetSafeNormal() * FMath::Min(Bounds.SphereRadius, ToCamera.Size() * 0.5f);
	}
	if (ASFSpatialRift* Rift = GetWorld()->SpawnActor<ASFSpatialRift>(Location, FRotator::ZeroRotator))
	{
		Rift->Open(RiftMaterial, FMath::Clamp(Bounds.SphereRadius * 2.8f, 70.f, 300.f), RiftDuration, SpinDirection);
	}
}

/** Cherche un emplacement libre devant le joueur pour ReleasingItem. */
bool ASFSpatialBag::FindReleaseSpot(const ASFCharacter* Player, FVector& OutLocation) const
{
	const UStaticMeshComponent* Mesh = ReleasingItem->GetItemMeshComponent();
	if (!Mesh)
	{
		return false;
	}
	const FBoxSphereBounds Bounds = Mesh->Bounds;
	const FVector Extent = Bounds.BoxExtent;
	const FVector Origin = Player->GetActorLocation();
	const FVector Forward = Player->GetActorForwardVector();
	const FHitResult& Look = Player->LookHit;
	const FVector Aim = Look.bBlockingHit ? Look.ImpactPoint : Look.TraceEnd;

	const float Wanted = FVector::DotProduct(Aim - Origin, Forward) - Look.ImpactNormal.Size2D() * Extent.Size2D();
	const float Minimum = Player->GetCapsuleComponent()->GetScaledCapsuleRadius() + Extent.Size2D() + 20.f;
	const FVector Front = Origin + Forward * FMath::Max(Wanted, Minimum);

	const float Floor = Origin.Z - Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 50.f;
	const float AimHeight = Look.ImpactNormal.Z > 0.7f ? Aim.Z + 5.f : Floor;
	const FVector Start(Front.X, Front.Y, FMath::Max(Floor, AimHeight) + Extent.Z);

	const TArray<AActor*> Ignore;
	FHitResult Down;
	const bool bHitDown = UKismetSystemLibrary::BoxTraceSingle(this, Start, Start - FVector(0.f, 0.f, 2000.f), Extent,
		FRotator::ZeroRotator, UEngineTypes::ConvertToTraceType(ECC_Visibility), false, Ignore, EDrawDebugTrace::None, Down, true);
	const FVector Target = bHitDown ? Down.Location + FVector(0.f, 0.f, 3.f) : Start;

	FHitResult Wall;
	const bool bBlocked = UKismetSystemLibrary::LineTraceSingle(this, Origin, FVector(Target.X, Target.Y, Origin.Z),
		UEngineTypes::ConvertToTraceType(ECC_Visibility), false, Ignore, EDrawDebugTrace::None, Wall, true);

	OutLocation = Target - (Bounds.Origin - ReleasingItem->GetActorLocation());
	return !Down.bStartPenetrating && !bBlocked;
}
