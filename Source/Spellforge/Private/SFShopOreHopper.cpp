#include "SFShopOreHopper.h"
#include "Engine/GameInstance.h"
#include "SFCharacter.h"
#include "SFMineralBase.h"
#include "SFShopSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"

/** Crée le meuble (mesh à renseigner) et le volume de livraison de l'entonnoir. */
ASFShopOreHopper::ASFShopOreHopper()
{
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	RootComponent = Body;

	DeliveryVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("DeliveryVolume"));
	DeliveryVolume->SetupAttachment(Body);
	DeliveryVolume->SetBoxExtent(FVector(40.f, 40.f, 20.f));
	DeliveryVolume->SetRelativeLocation(FVector(0.f, 0.f, 85.f));
	DeliveryVolume->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	DeliveryVolume->SetGenerateOverlapEvents(true);
}

/** Event : branche la détection des minerais dans l'entonnoir. */
void ASFShopOreHopper::BeginPlay()
{
	Super::BeginPlay();
	DeliveryVolume->OnComponentBeginOverlap.AddUniqueDynamic(this, &ASFShopOreHopper::OnDeliveryBeginOverlap);
}

/** Event : un objet entre dans l'entonnoir ; un minerai est compté puis avalé. */
void ASFShopOreHopper::OnDeliveryBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ASFMineralBase* Ore = Cast<ASFMineralBase>(OtherActor);
	if (!Ore || Ore->IsActorBeingDestroyed())
	{
		return;
	}
	USFShopSubsystem* Shop = GetGameInstance()->GetSubsystem<USFShopSubsystem>();
	if (!Shop)
	{
		return;
	}
	// Sans type renseigné, le nom de la classe sert de type de minerai.
	const FName OreType = Ore->OreType.IsNone() ? Ore->GetClass()->GetFName() : Ore->OreType;

	// Le joueur ne doit pas garder en main un minerai que la trémie avale.
	ASFCharacter* Player = Cast<ASFCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (Player && Player->GrabbedActor == Ore)
	{
		Player->ReleaseObject(false);
	}
	if (SwallowEffect)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, SwallowEffect, Ore->GetActorLocation());
	}
	UGameplayStatics::PlaySoundAtLocation(this, SwallowSound, Ore->GetActorLocation());
	Ore->Destroy();
	// Le total cumulé est persistant ; il peut débloquer des articles.
	Shop->RegisterDelivery(OreType, 1);
}
