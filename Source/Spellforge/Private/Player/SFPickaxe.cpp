// SpellForge - pioche du joueur (sf-02).

#include "Player/SFPickaxe.h"

#include "Components/StaticMeshComponent.h"
#include "Core/SFCollision.h"
#include "Core/SFGameplayTags.h"
#include "Core/SFMineable.h"
#include "Engine/World.h"
#include "Player/SFCharacter.h"
#include "Player/SFPlayerStatics.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "SFPickaxe"

ASFPickaxe::ASFPickaxe()
{
	ToolMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ToolMesh"));
	ToolMesh->SetCollisionProfileName(SFCollision::Profile_Grabbable);
	ToolMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	RootComponent = ToolMesh;
}

void ASFPickaxe::Interact_Implementation(AActor* InteractingActor)
{
	if (ASFCharacter* Character = Cast<ASFCharacter>(InteractingActor))
	{
		Character->EquipPickaxe(this);
	}
}

FText ASFPickaxe::GetInteractionText_Implementation() const
{
	return LOCTEXT("PickUp", "Ramasser la pioche");
}

bool ASFPickaxe::CanInteract_Implementation(AActor* InteractingActor) const
{
	const ASFCharacter* Character = Cast<ASFCharacter>(InteractingActor);
	return Character && !Character->GetPickaxe() && !IsEquipped();
}

void ASFPickaxe::AttachToCharacter(ASFCharacter* Character, USceneComponent* AttachParent, FName SocketName)
{
	if (!Character || !AttachParent)
	{
		return;
	}

	Wielder = Character;
	SetOwner(Character);

	ToolMesh->SetSimulatePhysics(false);
	ToolMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ToolMesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);

	AttachToComponent(AttachParent, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);
	const FTransform& Grip = SocketName.IsNone() ? CameraGripOffset : SocketGripOffset;
	SetActorRelativeLocation(Grip.GetLocation());
	SetActorRelativeRotation(Grip.GetRotation());

	OnEquipped(Character);
}

void ASFPickaxe::DetachFromCharacter(const FVector& Location, const FVector& Velocity)
{
	if (!Wielder)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(ImpactTimer);
	SetStowed(false);
	Wielder = nullptr;
	SetOwner(nullptr);

	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);

	ToolMesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::None);
	ToolMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	// Sans collision simple sur le mesh, la physique est impossible : la pioche reste alors en place.
	ToolMesh->SetSimulatePhysics(true);
	if (ToolMesh->IsSimulatingPhysics())
	{
		ToolMesh->SetPhysicsLinearVelocity(Velocity);
	}

	OnDropped();
}

void ASFPickaxe::SetStowed(bool bNewStowed)
{
	bStowed = bNewStowed;
	SetActorHiddenInGame(bNewStowed);
	if (bNewStowed)
	{
		GetWorldTimerManager().ClearTimer(ImpactTimer);
	}
}

bool ASFPickaxe::Swing()
{
	const UWorld* World = GetWorld();
	if (!World || !IsEquipped() || bStowed || World->GetTimeSeconds() - LastSwingTime < SwingInterval)
	{
		return false;
	}

	LastSwingTime = World->GetTimeSeconds();
	OnSwingStarted();

	if (ImpactDelay > 0.f)
	{
		GetWorldTimerManager().SetTimer(ImpactTimer, this, &ASFPickaxe::PerformImpact, ImpactDelay, false);
	}
	else
	{
		PerformImpact();
	}
	return true;
}

void ASFPickaxe::PerformImpact()
{
	FHitResult Hit;
	if (Wielder && SFPlayer::TraceFromView(Wielder, MiningRange, ECC_Visibility, nullptr, Hit))
	{
		ApplyHit(Hit);
	}
}

bool ASFPickaxe::ApplyHit(const FHitResult& Hit)
{
	if (!Wielder)
	{
		return false;
	}

	UObject* Target = nullptr;
	if (Hit.GetActor() && Hit.GetActor()->Implements<USFMineable>())
	{
		Target = Hit.GetActor();
	}
	else if (Hit.GetComponent() && Hit.GetComponent()->Implements<USFMineable>())
	{
		Target = Hit.GetComponent();
	}

	bool bProducedOre = false;
	if (Target)
	{
		const float Damage = SFPlayer::ValueForLevel(DamageByUpgradeLevel,
			SFPlayer::GetUpgradeLevel(this, SFGameplayTags::Upgrade_Pickaxe_Damage), 0.f);
		const float ShinyChance = SFPlayer::ValueForLevel(ShinyChanceByUpgradeLevel,
			SFPlayer::GetUpgradeLevel(this, SFGameplayTags::Upgrade_Pickaxe_Shiny), 0.f);
		bProducedOre = ISFMineable::Execute_ApplyMiningDamage(Target, Damage, FMath::Clamp(ShinyChance, 0.f, 1.f), Wielder);
	}

	OnSwingImpact(Hit, Target != nullptr, bProducedOre);
	return Target != nullptr;
}

#undef LOCTEXT_NAMESPACE
