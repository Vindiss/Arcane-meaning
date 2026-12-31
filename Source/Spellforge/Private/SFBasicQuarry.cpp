#include "SFBasicQuarry.h"
#include "SFComponentUtils.h"
#include "SFDepositV2.h"
#include "SFGisementBase.h"
#include "SFMineralBase.h"
#include "Components/ShapeComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "NiagaraSystem.h"

/** Event : mémorise la position du foret et branche la détection de gisement. */
void ASFBasicQuarry::BeginPlay()
{
	Super::BeginPlay();
	bEquippable = false;
	if (const USceneComponent* Drill = SFFindComponent<USceneComponent>(this, TEXT("Drill")))
	{
		DrillStartVector = Drill->GetRelativeLocation();
		DrillEndVector = DrillStartVector + FVector(0.f, 0.f, -110.f);
	}
	if (UShapeComponent* Check = SFFindComponent<UShapeComponent>(this, TEXT("DepositCheck")))
	{
		Check->OnComponentBeginOverlap.AddUniqueDynamic(this, &ASFBasicQuarry::OnDepositBeginOverlap);
		Check->OnComponentEndOverlap.AddUniqueDynamic(this, &ASFBasicQuarry::OnDepositEndOverlap);
		// Une foreuse déjà posée sur un gisement ne reçoit pas l'événement d'entrée : on le rejoue.
		TArray<UPrimitiveComponent*> Already;
		Check->GetOverlappingComponents(Already);
		for (UPrimitiveComponent* Component : Already)
		{
			if (!bMining)
			{
				OnDepositBeginOverlap(Check, Component->GetOwner(), Component, 0, false, FHitResult());
			}
		}
	}
}

/** Event : sons, descente du foret et minage. */
void ASFBasicQuarry::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (DrillMove.Direction != 0)
	{
		DrillMove.Advance(DeltaSeconds, DrillLength);
		if (USceneComponent* Drill = SFFindComponent<USceneComponent>(this, TEXT("Drill")))
		{
			const float Alpha = DrillCurve.GetRichCurveConst()->Eval(DrillMove.Time);
			Drill->SetRelativeLocation(FMath::Lerp(DrillStartVector, DrillEndVector, Alpha));
		}
	}

	UpdateRunAudio(DeltaSeconds);
	if (bIsActive)
	{
		Trace();
		const ASFGisementBase* Gisement = Cast<ASFGisementBase>(DrillHit.GetActor());
		if (bMining && !(Gisement && Gisement->bEmpty))
		{
			Mining(DeltaSeconds);
		}
	}
}

/** Cherche le gisement sous la foreuse. */
void ASFBasicQuarry::Trace()
{
	const USceneComponent* Origin = SFFindComponent<USceneComponent>(this, TEXT("RaytraceVector"));
	if (!Origin)
	{
		return;
	}
	const FVector Start = Origin->GetComponentLocation();
	const TArray<AActor*> Ignore;
	UKismetSystemLibrary::LineTraceSingle(this, Start, Start + Origin->GetForwardVector() * 350.f,
		UEngineTypes::ConvertToTraceType(ECC_Visibility), false, Ignore, EDrawDebugTrace::ForOneFrame, DrillHit, true);
}

/** Fait tourner le foret et inflige les dégâts au gisement. */
void ASFBasicQuarry::Mining(float DeltaSeconds)
{
	CurrentDrillSpeed = FMath::FInterpTo(CurrentDrillSpeed, TargetDrillSpeed, DeltaSeconds, Acceleration);
	if (USceneComponent* Drill = SFFindComponent<USceneComponent>(this, TEXT("Drill")))
	{
		Drill->AddRelativeRotation(FRotator(0.f, CurrentDrillSpeed * DeltaSeconds, 0.f));
	}
	AActor* Target = DrillHit.GetActor();
	if (Cast<ASFGisementBase>(Target) || Cast<ASFDepositV2>(Target))
	{
		UGameplayStatics::ApplyDamage(Target, Power * DeltaSeconds, nullptr, this, nullptr);
	}
}

/** Joue les sons selon l'état de la foreuse. */
void ASFBasicQuarry::UpdateRunAudio(float DeltaSeconds)
{
	const FVector Location = GetActorLocation();
	if (bIsActive != bPrevActive)
	{
		UGameplayStatics::PlaySoundAtLocation(this, bIsActive ? PowerOnSound : PowerOffSound, Location,
			FRotator::ZeroRotator, 0.6f, 1.f, 0.f, MachineAttenuation);
	}
	bPrevActive = bIsActive;

	if (!bIsActive || !bMining)
	{
		return;
	}
	MineSfxTimer += DeltaSeconds;
	if (MineSfxTimer <= 0.22f)
	{
		return;
	}
	UGameplayStatics::PlaySoundAtLocation(this, RockHitSound, Location, FRotator::ZeroRotator, 0.7f,
		FMath::FRandRange(0.85f, 1.2f), 0.f, MachineAttenuation);
	MineSfxTimer = 0.f;
	if (DrillHit.bBlockingHit)
	{
		const FVector Point = DrillHit.ImpactPoint + DrillHit.ImpactNormal * 18.f;
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, RockChips, Point,
			FRotationMatrix::MakeFromZ(DrillHit.ImpactNormal).Rotator());
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, RockDust, Point);
	}
}

/** Fait apparaître un minerai à la sortie de la foreuse. */
void ASFBasicQuarry::SpawnMineral(TSubclassOf<ASFMineralBase> MineralClass)
{
	const USceneComponent* SpawnPoint = SFFindComponent<USceneComponent>(this, TEXT("Ejectspawn"));
	const USceneComponent* Eject = SFFindComponent<USceneComponent>(this, TEXT("Eject"));
	if (!MineralClass || !SpawnPoint || !Eject)
	{
		return;
	}
	const FTransform Transform = SpawnPoint->GetComponentTransform();
	ASFMineralBase* Mineral = GetWorld()->SpawnActorDeferred<ASFMineralBase>(MineralClass, Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Mineral)
	{
		return;
	}
	Mineral->InitSpawn(15.f, 0.f, false, 10.f, 1.f, 0.f, false, FMath::RandRange(0, 10));
	Mineral->FinishSpawning(Transform);
	if (UStaticMeshComponent* Mesh = Mineral->GetItemMeshComponent())
	{
		Mesh->SetPhysicsLinearVelocity(Eject->GetForwardVector() * 100.f);
	}
	UGameplayStatics::PlaySoundAtLocation(this, PopSound, GetActorLocation(), FRotator::ZeroRotator, 0.7f,
		FMath::FRandRange(0.9f, 1.2f), 0.f, MachineAttenuation);
}

/** Event : un gisement entre dans la zone de forage. */
void ASFBasicQuarry::OnDepositBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!Cast<ASFGisementBase>(OtherActor) && !Cast<ASFDepositV2>(OtherActor))
	{
		return;
	}
	bMining = true;
	UGameplayStatics::PlaySoundAtLocation(this, PistonSound, GetActorLocation(), FRotator::ZeroRotator, 0.7f, 1.f, 0.f,
		MachineAttenuation);
	DrillMove.Play();
}

/** Event : un gisement quitte la zone de forage. */
void ASFBasicQuarry::OnDepositEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!Cast<ASFGisementBase>(OtherActor) && !Cast<ASFDepositV2>(OtherActor))
	{
		return;
	}
	bMining = false;
	UGameplayStatics::PlaySoundAtLocation(this, PistonSound, GetActorLocation(), FRotator::ZeroRotator, 1.6f, 0.8f, 0.f,
		MachineAttenuation);
	DrillMove.ReverseFromEnd(DrillLength);
}
