// SpellForge - minage (sf-03) : géode.

#include "Mining/SFGeode.h"

#include "Components/StaticMeshComponent.h"
#include "Core/SFCollision.h"
#include "Core/SFDataTableRows.h"
#include "Core/SFOreLibrary.h"
#include "Engine/StaticMesh.h"
#include "NiagaraComponent.h"

ASFGeode::ASFGeode()
{
	PrimaryActorTick.bCanEverTick = false;

	ShellMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShellMesh"));
	SetRootComponent(ShellMesh);
	ShellMesh->SetCollisionProfileName(SFCollision::Profile_Ore);
	ShellMesh->SetSimulatePhysics(true);
	ShellMesh->SetGenerateOverlapEvents(true);

	CoreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CoreMesh"));
	CoreMesh->SetupAttachment(ShellMesh);
	CoreMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	CoreMesh->SetGenerateOverlapEvents(false);

	ShinyEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("ShinyEffect"));
	ShinyEffect->SetupAttachment(CoreMesh);
	ShinyEffect->bAutoActivate = false;
}

void ASFGeode::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplyOreDefinition();
	UpdateVisuals();
}

void ASFGeode::BeginPlay()
{
	Super::BeginPlay();

	ApplyOreDefinition();
	UpdateVisuals();
}

void ASFGeode::InitializeFromOre(const FSFOreInstance& Ore)
{
	OreInstance = Ore;
	OreInstance.SetPurity(Ore.Purity);

	ApplyOreDefinition();
	UpdateVisuals();
}

void ASFGeode::Launch(const FVector& Velocity)
{
	if (ShellMesh->IsSimulatingPhysics())
	{
		ShellMesh->AddImpulse(Velocity, NAME_None, /*bVelChange*/ true);
	}
}

void ASFGeode::ApplyOreDefinition()
{
	FSFOreDefinition Definition;
	if (!USFOreLibrary::GetOreDefinition(OreInstance.OreType, Definition))
	{
		return;
	}

	if (Definition.Mass > 0.f)
	{
		ShellMesh->SetMassOverrideInKg(NAME_None, Definition.Mass, true);
	}
	ShellMesh->SetEnableGravity(!Definition.bNoGravity);

	if (!Definition.CoreMesh.IsNull())
	{
		if (UStaticMesh* Mesh = Definition.CoreMesh.LoadSynchronous())
		{
			CoreMesh->SetStaticMesh(Mesh);
		}
	}

	CoreMesh->SetVectorParameterValueOnMaterials(CoreColorParameterName, FVector(Definition.CoreColor));
}

void ASFGeode::UpdateVisuals()
{
	const float ShinyValue = OreInstance.bShiny ? 1.f : 0.f;

	ShellMesh->SetScalarParameterValueOnMaterials(PurityParameterName, OreInstance.GetClampedPurity() * PurityParameterScale);
	ShellMesh->SetScalarParameterValueOnMaterials(ShinyParameterName, ShinyValue);
	CoreMesh->SetScalarParameterValueOnMaterials(ShinyParameterName, ShinyValue);

	// L'effet n'a de sens que dans un monde de jeu démarré.
	if (HasActorBegunPlay())
	{
		if (OreInstance.bShiny)
		{
			ShinyEffect->Activate();
		}
		else
		{
			ShinyEffect->Deactivate();
		}
		OnGeodeVisualsUpdated(OreInstance);
	}
}

FSFOreInstance ASFGeode::GetOreInstance_Implementation() const
{
	FSFOreInstance Result = OreInstance;
	Result.SetPurity(OreInstance.Purity);
	return Result;
}

bool ASFGeode::CanBeGrabbed_Implementation() const
{
	return !Holder.IsValid();
}

void ASFGeode::OnGrabbed_Implementation(AActor* Grabber)
{
	Holder = Grabber;
	OnGeodeGrabbed(Grabber);
}

void ASFGeode::OnGrabReleased_Implementation(FVector Velocity)
{
	Holder.Reset();

	if (!Velocity.IsNearlyZero() && ShellMesh->IsSimulatingPhysics())
	{
		ShellMesh->SetPhysicsLinearVelocity(Velocity);
	}
	OnGeodeReleased();
}
