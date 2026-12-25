#include "SFMagicShop.h"
#include "SFSettingsSubsystem.h"
#include "SFCharacter.h"
#include "SFComponentUtils.h"
#include "Components/CapsuleComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Animation/AnimationAsset.h"

/** Active le Tick. */
ASFMagicShop::ASFMagicShop()
{
	PrimaryActorTick.bCanEverTick = true;
}

/** Event : fige le parchemin fermé et branche la zone. */
void ASFMagicShop::BeginPlay()
{
	Super::BeginPlay();
	if (UShapeComponent* Sphere = SFFindComponent<UShapeComponent>(this, TEXT("Sphere")))
	{
		Sphere->OnComponentBeginOverlap.AddUniqueDynamic(this, &ASFMagicShop::OnSphereBeginOverlap);
		Sphere->OnComponentEndOverlap.AddUniqueDynamic(this, &ASFMagicShop::OnSphereEndOverlap);
	}
	if (USkeletalMeshComponent* Mesh = SFFindComponent<USkeletalMeshComponent>(this, TEXT("SkeletalMesh")))
	{
		Mesh->PlayAnimation(ScrollAnimation, false);
		Mesh->Stop();
	}
}

/** Event : joue la fermeture du parchemin. */
void ASFMagicShop::CloseScroll()
{
	if (USkeletalMeshComponent* Mesh = SFFindComponent<USkeletalMeshComponent>(this, TEXT("SkeletalMesh")))
	{
		Mesh->PlayAnimation(ScrollAnimation, false);
		Mesh->SetPosition(4.f, false);
		Mesh->SetPlayRate(-1.5f);
	}
}

/** Event : joue l'ouverture du parchemin. */
void ASFMagicShop::RevealScroll()
{
	if (USkeletalMeshComponent* Mesh = SFFindComponent<USkeletalMeshComponent>(this, TEXT("SkeletalMesh")))
	{
		Mesh->PlayAnimation(ScrollAnimation, false);
		Mesh->SetPosition(0.f, false);
		Mesh->SetPlayRate(1.25f);
	}
}

/** Event : referme le parchemin après l'ouverture de la porte. */
void ASFMagicShop::CloseScrollAfterDoor()
{
	bKeepOpen = false;
	CloseScroll();
	bOpen = false;
}

/** Event : le joueur approche. */
void ASFMagicShop::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ASFCharacter* Character = Cast<ASFCharacter>(OtherActor);
	if (!Character)
	{
		return;
	}
	Player = Character;
	if (bUnlocked)
	{
		if (!bKeepOpen)
		{
			RevealScroll();
		}
		bOpen = true;
	}
	else
	{
		EnableInput(UGameplayStatics::GetPlayerController(this, 0));
		bPlayerInRange = true;
	}
}

/** Event : le joueur s'éloigne. */
void ASFMagicShop::OnSphereEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!Cast<ASFCharacter>(OtherActor))
	{
		return;
	}
	if (bUnlocked)
	{
		if (!bKeepOpen)
		{
			CloseScroll();
		}
		if (Player)
		{
			Player->bTouchScroll = false;
		}
		bOpen = bKeepOpen;
	}
	else
	{
		DisableInput(UGameplayStatics::GetPlayerController(this, 0));
		bPlayerInRange = false;
	}
}

/** Event : interaction F et orientation vers le joueur. */
void ASFMagicShop::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
	const USFSettingsSubsystem* Settings = USFSettingsSubsystem::Get(this);
	const FKey ActivateKey = Settings ? Settings->GetKey(SFKey::Activate) : EKeys::F;
	if (bPlayerInRange && Controller && Controller->WasInputKeyJustPressed(ActivateKey))
	{
		bUnlocked = true;
		bPlayerInRange = false;
		RevealScroll();
		bKeepOpen = true;
		bOpen = true;
		OnFirstInteract.Broadcast();
	}

	USkeletalMeshComponent* Mesh = SFFindComponent<USkeletalMeshComponent>(this, TEXT("SkeletalMesh"));
	const ACharacter* Character = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (!bOpen || !Mesh || !Character)
	{
		return;
	}
	const FRotator LookAt = UKismetMathLibrary::FindLookAtRotation(Mesh->GetComponentLocation(),
		Character->GetCapsuleComponent()->GetComponentLocation());
	const FRotator Target(0.f, LookAt.Yaw - 90.f, 0.f);
	const float Yaw = FMath::RInterpTo(Mesh->GetComponentRotation(), Target, DeltaSeconds, 2.f).Yaw;
	Mesh->SetWorldRotation(FRotator(0.f, Yaw, 0.f));
}
