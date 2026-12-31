#include "SFDynamite.h"
#include "SFVeinVolume.h"
#include "SFCaveProps.h"
#include "SFCharacter.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/PointLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

/** Clic droit : allume la mèche. */
void ASFDynamite::SecondaryUse()
{
	LightFuse();
}

/** Allume la mèche (sans effet si elle brûle déjà). */
void ASFDynamite::LightFuse()
{
	UStaticMeshComponent* Mesh = GetItemMeshComponent();
	if (bLit || !Mesh)
	{
		return;
	}
	bLit = true;
	if (FuseEffect)
	{
		Flame = UNiagaraFunctionLibrary::SpawnSystemAttached(FuseEffect, Mesh, NAME_None, FuseTip,
			FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true);
		if (Flame)
		{
			Flame->SetUsingAbsoluteRotation(true);
			Flame->SetRelativeScale3D(FVector(FuseEffectScale));
		}
	}
	Sizzle();
	GetWorldTimerManager().SetTimer(SizzleHandle, this, &ASFDynamite::Sizzle, 0.35f, true);
	GetWorldTimerManager().SetTimer(FuseHandle, this, &ASFDynamite::Explode, FuseTime, false);
}

/** Event : la flamme suit le rendu du bâton (en main ou dans le monde). */
void ASFDynamite::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UStaticMeshComponent* Mesh = GetItemMeshComponent();
	if (Flame && Mesh && Flame->FirstPersonPrimitiveType != Mesh->FirstPersonPrimitiveType)
	{
		Flame->SetFirstPersonPrimitiveType(Mesh->FirstPersonPrimitiveType);
	}
}

/** Un tic de la mèche. */
void ASFDynamite::Sizzle()
{
	if (const UStaticMeshComponent* Mesh = GetItemMeshComponent())
	{
		if (FuseSound && !IsHidden())
		{
			UGameplayStatics::PlaySoundAtLocation(this, FuseSound, Mesh->GetComponentLocation(), 0.35f, 2.f);
		}
	}
}

/** Retire le bâton des mains du joueur avant sa destruction. */
void ASFDynamite::LeavePlayerHands()
{
	ASFCharacter* Player = Cast<ASFCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Player || Player->GrabbedActor != this)
	{
		return;
	}
	if (Player->IsEquipped())
	{
		Player->UnEquip(false);
	}
	else
	{
		Player->ReleaseObject(false);
	}
}

/** Poussière, éclats et éclair de lumière. */
void ASFDynamite::SpawnBlastEffects(const FVector& Location) const
{
	if (BlastDust)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, BlastDust, Location, FRotator::ZeroRotator, FVector(5.f));
	}
	if (BlastChips)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, BlastChips, Location, FRotator::ZeroRotator, FVector(2.5f));
	}
}

/** Détruit les rochers alentour puis le bâton. */
void ASFDynamite::Explode()
{
	const UStaticMeshComponent* Mesh = GetItemMeshComponent();
	UWorld* World = GetWorld();
	const FVector Center = Mesh ? Mesh->Bounds.Origin : GetActorLocation();
	LeavePlayerHands();

	// Tout rocher dont la boîte englobante touche le rayon disparaît.
	TArray<AStaticMeshActor*> Broken;
	TArray<ASFItemBase*> Loose;
	for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
	{
		if (SFIsBlastableProp(*It)
			&& It->GetStaticMeshComponent()->Bounds.GetBox().ComputeSquaredDistanceToPoint(Center) <= FMath::Square(BlastRadius))
		{
			Broken.Add(*It);
		}
	}
	for (AStaticMeshActor* Prop : Broken)
	{
		const FVector Where = Prop->GetStaticMeshComponent()->Bounds.Origin;
		SpawnBlastEffects(Where);
		Prop->Destroy();
	}

	for (TActorIterator<ASFVeinVolume> It(World); It; ++It)
	{
		It->Carve(Center, VeinBlastRadius, FVector::UpVector);
	}

	// Réveille les objets voisins pour qu'ils tombent si leur support a disparu.
	for (TActorIterator<ASFItemBase> It(World); It; ++It)
	{
		UStaticMeshComponent* Other = It->GetItemMeshComponent();
		if (*It != this && Other && Other->IsSimulatingPhysics()
			&& FVector::Dist(Other->Bounds.Origin, Center) <= BlastRadius * 2.f)
		{
			Other->WakeRigidBody();
		}
	}

	SpawnBlastEffects(Center);
	if (ExplosionSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ExplosionSound, Center, 2.f, 0.45f);
	}
	if (APointLight* Flash = World->SpawnActor<APointLight>(Center + FVector(0.f, 0.f, 40.f), FRotator::ZeroRotator))
	{
		Flash->SetMobility(EComponentMobility::Movable);
		UPointLightComponent* Light = Cast<UPointLightComponent>(Flash->GetLightComponent());
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(600.f);
		Light->SetAttenuationRadius(BlastRadius * 4.f);
		Light->SetLightColor(FLinearColor(1.f, 0.5f, 0.15f));
		Flash->SetLifeSpan(0.15f);
	}
	Destroy();
}
