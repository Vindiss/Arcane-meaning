#include "SFBottomlessHole.h"
#include "SFCharacter.h"
#include "SFIngotBase.h"
#include "SFItemBase.h"
#include "SFMineralBase.h"
#include "Components/ArrowComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

ASFBottomlessHole::ASFBottomlessHole()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("HoleRoot"));
	TeleportTarget = CreateDefaultSubobject<UArrowComponent>(TEXT("TeleportTarget"));
	TeleportTarget->SetupAttachment(RootComponent);
	TeleportTarget->SetArrowColor(FLinearColor(0.1f, 0.9f, 1.f));
	TeleportTarget->ArrowSize = 2.f;
	TeleportTarget->bIsScreenSizeScaled = true;
}

/** Event : branche la détection sur le composant du Blueprint. */
void ASFBottomlessHole::BeginPlay()
{
	Super::BeginPlay();
	TArray<UPrimitiveComponent*> Primitives;
	GetComponents<UPrimitiveComponent>(Primitives);
	for (UPrimitiveComponent* Primitive : Primitives)
	{
		if (Primitive && Primitive->GetFName() == DetectorName)
		{
			Primitive->OnComponentBeginOverlap.AddUniqueDynamic(this, &ASFBottomlessHole::OnDetectorOverlap);
		}
	}
}

/** Event : un acteur entre dans la zone. */
void ASFBottomlessHole::OnDetectorOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!OtherActor || OtherActor == this || !TeleportTarget)
	{
		return;
	}
	// Seul le composant racine d'un acteur compte : une pièce annexe qui touche la zone ne déclenche rien.
	if (OtherComp != OtherActor->GetRootComponent())
	{
		return;
	}

	// Le joueur lâche l'objet qu'il tient avant qu'il disparaisse ou parte ailleurs.
	if (ASFCharacter* Player = Cast<ASFCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		if (Player->GrabbedActor == OtherActor)
		{
			Player->ReleaseObject(false);
		}
	}

	if (OtherActor->IsA<ASFMineralBase>() || OtherActor->IsA<ASFIngotBase>())
	{
		UGameplayStatics::PlaySound2D(this, DestroySound);
		OtherActor->Destroy();
		return;
	}

	if (OtherActor->IsA<ASFItemBase>() || OtherActor->IsA<ACharacter>())
	{
		if (UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(OtherActor->GetRootComponent()))
		{
			Root->SetPhysicsLinearVelocity(FVector::ZeroVector);
			Root->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
		}
		OtherActor->TeleportTo(TeleportTarget->GetComponentLocation(), OtherActor->GetActorRotation());
	}
}
