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

ASFPickaxe::ASFPickaxe()
{
	ToolMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ToolMesh"));
	ToolMesh->SetCollisionProfileName(SFCollision::Profile_Grabbable);
	ToolMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	RootComponent = ToolMesh;
}

bool ASFPickaxe::CanBeGrabbed_Implementation() const
{
	return !IsEquipped();
}

void ASFPickaxe::OnGrabbed_Implementation(AActor* Grabber)
{
	ASFCharacter* Character = Cast<ASFCharacter>(Grabber);
	if (!Character)
	{
		return;
	}

	Wielder = Character;
	SetOwner(Character);

	ToolMesh->SetSimulatePhysics(false);
	ToolMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ToolMesh->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);

	FName SocketName = NAME_None;
	USceneComponent* AttachParent = Character->FindToolAttachment(SocketName);
	AttachToComponent(AttachParent, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);

	const FTransform& Grip = SocketName.IsNone() ? CameraGripOffset : SocketGripOffset;
	SetActorRelativeLocation(Grip.GetLocation());
	SetActorRelativeRotation(Grip.GetRotation());

	OnEquipped(Character);
}

void ASFPickaxe::OnGrabReleased_Implementation(FVector Velocity)
{
	if (!Wielder)
	{
		return;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	SFPlayer::GetViewPoint(Wielder, ViewLocation, ViewRotation);
	const FVector Forward = ViewRotation.Vector();

	// La sortie s'arrête avant un mur pour ne pas faire tomber la pioche derrière le décor.
	FVector DropLocation = ViewLocation + Forward * DropDistance;
	FHitResult Hit;
	if (SFPlayer::TraceFromView(Wielder, DropDistance, ECC_Visibility, this, Hit))
	{
		DropLocation = ViewLocation + Forward * FMath::Max(Hit.Distance - 20.f, 0.f);
	}

	GetWorldTimerManager().ClearTimer(ImpactTimer);
	Wielder = nullptr;
	SetOwner(nullptr);

	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorLocation(DropLocation, false, nullptr, ETeleportType::TeleportPhysics);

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

bool ASFPickaxe::Swing()
{
	const UWorld* World = GetWorld();
	if (!World || !IsEquipped() || World->GetTimeSeconds() - LastSwingTime < SwingInterval)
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
