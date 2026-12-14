// SpellForge - base des objets de construction (sf-06).

#include "Building/SFBuildable.h"

#include "Building/SFBuildComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/SFCollision.h"
#include "Core/SFGameplayTags.h"
#include "Core/SFProgressionSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "UObject/ConstructorHelpers.h"

ASFBuildable::ASFBuildable()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	RootComponent = Mesh;
	Mesh->SetCollisionProfileName(SFCollision::Profile_Grabbable);
	Mesh->BodyInstance.bSimulatePhysics = true;
	Mesh->BodyInstance.bNotifyRigidBodyCollision = true;
	Mesh->SetGenerateOverlapEvents(true);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Cube.Succeeded())
	{
		Mesh->SetStaticMesh(Cube.Object);
	}
}

void ASFBuildable::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Mesh->SetMassOverrideInKg(NAME_None, GetDesiredMass());
}

void ASFBuildable::BeginPlay()
{
	Super::BeginPlay();
	Mesh->OnComponentHit.AddDynamic(this, &ASFBuildable::HandleHit);

	const UGameInstance* GameInstance = GetGameInstance();
	if (USFProgressionSubsystem* Progression = GameInstance ? GameInstance->GetSubsystem<USFProgressionSubsystem>() : nullptr)
	{
		Progression->OnUpgradeChanged.AddDynamic(this, &ASFBuildable::HandleUpgradeChanged);
	}
}

void ASFBuildable::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	const UGameInstance* GameInstance = GetGameInstance();
	if (USFProgressionSubsystem* Progression = GameInstance ? GameInstance->GetSubsystem<USFProgressionSubsystem>() : nullptr)
	{
		Progression->OnUpgradeChanged.RemoveDynamic(this, &ASFBuildable::HandleUpgradeChanged);
	}
	Super::EndPlay(EndPlayReason);
}

bool ASFBuildable::CanBeGrabbed_Implementation() const
{
	return !bHeld;
}

void ASFBuildable::OnGrabbed_Implementation(AActor* Grabber)
{
	// Le joueur exige un corps simulé juste après cet appel : la physique est rétablie ici.
	Unstabilize();
	Mesh->SetSimulatePhysics(true);
	SavedResponses = Mesh->GetCollisionResponseToChannels();
	bHeld = true;
	Holder = Grabber;
	OnHeldStateChanged();

	if (USFBuildComponent* Build = Grabber ? Grabber->FindComponentByClass<USFBuildComponent>() : nullptr)
	{
		Build->NotifyHeld(this);
	}
}

void ASFBuildable::OnGrabReleased_Implementation(FVector Velocity)
{
	const AActor* PreviousHolder = Holder.Get();
	const bool bWasHidden = bPreviewHidden;
	SetPreviewHidden(false);
	bHeld = false;
	Holder.Reset();
	OnHeldStateChanged();

	if (USFBuildComponent* Build = PreviousHolder ? PreviousHolder->FindComponentByClass<USFBuildComponent>() : nullptr)
	{
		Build->NotifyReleased(this, Velocity, bWasHidden);
	}
}

void ASFBuildable::PlaceAt(const FVector& Location, const FQuat& Rotation)
{
	SetActorLocationAndRotation(Location, Rotation, false, nullptr, ETeleportType::TeleportPhysics);
	if (Mesh->IsSimulatingPhysics())
	{
		Mesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
		Mesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		Mesh->WakeRigidBody();
	}
	OnPlaced.Broadcast();
}

void ASFBuildable::Stabilize()
{
	if (bHeld || bStabilized)
	{
		return;
	}
	bStabilized = true;
	Mesh->SetSimulatePhysics(false);
	OnStabilizedChanged.Broadcast(true);
}

void ASFBuildable::Unstabilize()
{
	if (!bStabilized)
	{
		return;
	}
	bStabilized = false;
	Mesh->SetSimulatePhysics(true);
	OnStabilizedChanged.Broadcast(false);
}

void ASFBuildable::SetPreviewHidden(bool bHide)
{
	if (bPreviewHidden == bHide)
	{
		return;
	}
	bPreviewHidden = bHide;
	SetActorHiddenInGame(bHide);
	if (bHide)
	{
		Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	}
	else
	{
		Mesh->SetCollisionResponseToChannels(SavedResponses);
	}
}

void ASFBuildable::GetPlacementBox(FVector& OutCenter, FVector& OutExtent) const
{
	const UStaticMesh* StaticMesh = Mesh->GetStaticMesh();
	const FBox Box = StaticMesh ? StaticMesh->GetBoundingBox() : FBox(FVector(-25.f), FVector(25.f));
	const FVector Scale = Mesh->GetComponentScale();
	OutCenter = Box.GetCenter() * Scale;
	OutExtent = Box.GetExtent() * Scale.GetAbs();
}

void ASFBuildable::HandleHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (OtherActor != this && !Cast<APawn>(OtherActor) && HasStabilizationUpgrade())
	{
		Stabilize();
	}
}

void ASFBuildable::HandleUpgradeChanged(FGameplayTag UpgradeTag, int32 NewLevel)
{
	if (UpgradeTag == SFGameplayTags::Upgrade_Build_Stabilization && NewLevel > 0
		&& Mesh->GetPhysicsLinearVelocity().Size() <= RestingSpeed)
	{
		Stabilize();
	}
}

bool ASFBuildable::HasStabilizationUpgrade() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	const USFProgressionSubsystem* Progression = GameInstance ? GameInstance->GetSubsystem<USFProgressionSubsystem>() : nullptr;
	return Progression && Progression->GetUpgradeLevel(SFGameplayTags::Upgrade_Build_Stabilization) > 0;
}
