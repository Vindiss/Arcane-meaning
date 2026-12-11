// SpellForge - tests de l'ascenseur (sf-04) : objet vendable minimal.

#include "SFElevatorTestSellable.h"
#include "Components/SphereComponent.h"
#include "Core/SFCollision.h"

ASFElevatorTestSellable::ASFElevatorTestSellable()
{
	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->InitSphereRadius(10.f);
	Sphere->SetCollisionProfileName(SFCollision::Profile_Ore);
	RootComponent = Sphere;
}
