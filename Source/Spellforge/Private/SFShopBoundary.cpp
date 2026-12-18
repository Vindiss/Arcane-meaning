#include "SFShopBoundary.h"
#include "SFShopSphere.h"
#include "Components/BoxComponent.h"

/** Crée le volume de la ligne rouge (à étirer sur la largeur de la sortie). */
ASFShopBoundary::ASFShopBoundary()
{
	Line = CreateDefaultSubobject<UBoxComponent>(TEXT("Line"));
	RootComponent = Line;
	Line->SetBoxExtent(FVector(150.f, 10.f, 150.f));
	Line->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Line->SetGenerateOverlapEvents(true);
}

/** Event : branche la détection des sphères. */
void ASFShopBoundary::BeginPlay()
{
	Super::BeginPlay();
	Line->OnComponentBeginOverlap.AddUniqueDynamic(this, &ASFShopBoundary::OnLineBeginOverlap);
}

/** Event : une sphère franchit la ligne ; si elle n'est pas payée, elle disparaît avec un éclair. */
void ASFShopBoundary::OnLineBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ASFShopSphere* Sphere = Cast<ASFShopSphere>(OtherActor);
	// Une sphère payée peut sortir librement ; VanishUnpaid l'ignore de toute façon.
	if (Sphere && !Sphere->bPaid)
	{
		Sphere->VanishUnpaid(true);
	}
}
