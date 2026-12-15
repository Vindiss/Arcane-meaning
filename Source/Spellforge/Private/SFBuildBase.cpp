#include "SFBuildBase.h"
#include "SFComponentUtils.h"
#include "SFFloor.h"
#include "Components/ShapeComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundBase.h"

/** Event : branche la détection de contact avec le sol. */
void ASFBuildBase::BeginPlay()
{
	Super::BeginPlay();
	if (UShapeComponent* Box = SFFindComponent<UShapeComponent>(this, TEXT("Box")))
	{
		Box->OnComponentBeginOverlap.AddUniqueDynamic(this, &ASFBuildBase::OnGroundBeginOverlap);
		Box->OnComponentEndOverlap.AddUniqueDynamic(this, &ASFBuildBase::OnGroundEndOverlap);
	}
}

/** Event : couleur du contour selon le contact avec le sol. */
void ASFBuildBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (UStaticMeshComponent* Mesh = GetItemMeshComponent())
	{
		Mesh->SetCustomDepthStencilValue(bIsTouchingGround ? 2 : 1);
	}
}

/** Event : fige ou défige la construction si elle touche le sol. */
void ASFBuildBase::ToggleFreeze()
{
	if (bIsTouchingGround)
	{
		UnFreeze();
		UGameplayStatics::PlaySoundAtLocation(this, FreezeSound, LocationOffset);
	}
}

/** Active ou coupe la physique selon l'état figé. */
void ASFBuildBase::UnFreeze()
{
	static const FName FreezeName(TEXT("Object.Freeze"));
	const FGameplayTag FreezeTag = FGameplayTag::RequestGameplayTag(FreezeName, false);
	UStaticMeshComponent* Mesh = GetItemMeshComponent();
	if (ObjectState.HasTag(FreezeTag))
	{
		if (Mesh)
		{
			Mesh->SetSimulatePhysics(true);
		}
		ObjectState.RemoveTag(FreezeTag);
	}
	else
	{
		ObjectState.AddTag(FreezeTag);
		if (Mesh)
		{
			Mesh->SetSimulatePhysics(false);
		}
	}
}

/** Event : allume ou éteint la construction. */
void ASFBuildBase::ToggleOnOff()
{
	bIsActive = !bIsActive;
	UKismetSystemLibrary::PrintString(this, bIsActive ? TEXT(" ON") : TEXT(" OFF"));
}

/** Event : la zone « Box » entre en contact avec un sol. */
void ASFBuildBase::OnGroundBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (Cast<ASFFloor>(OtherActor))
	{
		bIsTouchingGround = true;
	}
}

/** Event : la zone « Box » quitte un sol. */
void ASFBuildBase::OnGroundEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (Cast<ASFFloor>(OtherActor))
	{
		bIsTouchingGround = false;
	}
}
