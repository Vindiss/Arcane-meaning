// SpellForge - minerai factice pour les tests de la boutique (sf-05).

#include "SFShopTestOre.h"
#include "Components/SphereComponent.h"
#include "Core/SFCollision.h"

ASFShopTestOre::ASFShopTestOre()
{
	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	SetRootComponent(Sphere);
	Sphere->InitSphereRadius(10.f);
	Sphere->SetCollisionProfileName(SFCollision::Profile_Ore);
}
