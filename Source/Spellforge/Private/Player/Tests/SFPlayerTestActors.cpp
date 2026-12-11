// SpellForge - acteurs factices pour les tests d'automatisation du joueur (sf-02).

#include "SFPlayerTestActors.h"

#include "Components/BoxComponent.h"
#include "Core/SFCollision.h"

ASFTestGrabbable::ASFTestGrabbable()
{
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->SetBoxExtent(FVector(20.f));
	Box->SetCollisionProfileName(SFCollision::Profile_Grabbable);
	Box->BodyInstance.bSimulatePhysics = true;
	RootComponent = Box;
}

void ASFTestGrabbable::OnGrabbed_Implementation(AActor* Grabber)
{
	++GrabCount;
}

void ASFTestGrabbable::OnGrabReleased_Implementation(FVector Velocity)
{
	++ReleaseCount;
	LastVelocity = Velocity;
}

void ASFTestInteractable::Interact_Implementation(AActor* InteractingActor)
{
	++InteractCount;
	LastInteractingActor = InteractingActor;
}

bool ASFTestMineable::ApplyMiningDamage_Implementation(float Damage, float ShinyChance, AActor* Source)
{
	++HitCount;
	LastDamage = Damage;
	LastShinyChance = ShinyChance;
	LastSource = Source;
	return false;
}
