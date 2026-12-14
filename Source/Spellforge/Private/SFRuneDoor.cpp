#include "SFRuneDoor.h"
#include "SFComponentUtils.h"
#include "SFMagicShop.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraFunctionLibrary.h"
#include "Sound/SoundBase.h"
#include "NiagaraSystem.h"

/** Active le Tick. */
ASFRuneDoor::ASFRuneDoor()
{
	PrimaryActorTick.bCanEverTick = true;
}

/** Event : prépare les matériaux et écoute le parchemin. */
void ASFRuneDoor::BeginPlay()
{
	Super::BeginPlay();
	if (UStaticMeshComponent* Door = SFFindComponent<UStaticMeshComponent>(this, TEXT("DoorMesh")))
	{
		DoorMID = Door->CreateDynamicMaterialInstance(0);
	}
	Runes.Reset();
	RuneMIDs.Reset();
	for (int32 Index = 0; Index < 8; ++Index)
	{
		UStaticMeshComponent* Rune = SFFindComponent<UStaticMeshComponent>(this, *FString::Printf(TEXT("Rune_%d"), Index));
		Runes.Add(Rune);
		RuneMIDs.Add(Rune ? Rune->CreateDynamicMaterialInstance(0) : nullptr);
	}
	SlotLocal = {
		FVector(-1.3f, 14.f, 231.1f), FVector(-57.f, 14.f, 200.f), FVector(62.3f, 14.f, 200.f),
		FVector(-78.3f, 14.f, 129.7f), FVector(80.9f, 14.f, 129.7f), FVector(-35.8f, 14.f, 74.3f),
		FVector(34.5f, 14.f, 74.3f), FVector(0.f, 14.f, 148.65f) };
	if (IsValid(ScrollActor))
	{
		ScrollActor->OnFirstInteract.AddUniqueDynamic(this, &ASFRuneDoor::StartSequence);
	}
}

/** Event : lance la séquence d'ouverture. */
void ASFRuneDoor::StartSequence()
{
	if (bRunning || bFinished)
	{
		return;
	}
	ComputeStartPositions();
	T = -ScrollOpenDelay;
	bRunning = true;
}

/** Calcule la position de départ des runes sur la feuille. */
void ASFRuneDoor::ComputeStartPositions()
{
	StartLocs.Reset();
	for (const FVector& Slot : SlotLocal)
	{
		StartLocs.Add(FVector(Slot.X * LayoutScale, SheetY, SheetZ + (Slot.Z - 148.65f) * LayoutScale));
	}
}

/** Event : anime les runes et la porte. */
void ASFRuneDoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bRunning)
	{
		return;
	}
	T += DeltaSeconds;
	for (int32 Index = 0; Index < 8; ++Index)
	{
		UpdateRune(Index);
	}
	UpdateDoorFX();
}

/** Déplace, tourne, redimensionne et éclaire une rune. */
void ASFRuneDoor::UpdateRune(int32 Index)
{
	UStaticMeshComponent* Rune = Runes.IsValidIndex(Index) ? Runes[Index].Get() : nullptr;
	const UStaticMeshComponent* Door = SFFindComponent<UStaticMeshComponent>(this, TEXT("DoorMesh"));
	const USkeletalMeshComponent* Scroll = SFFindComponent<USkeletalMeshComponent>(ScrollActor, TEXT("SkeletalMesh"));
	if (!Rune || !Door || !Scroll || !StartLocs.IsValidIndex(Index))
	{
		return;
	}
	const float I = static_cast<float>(Index);
	const float A = FMath::Clamp((T - FlightStart - FlightStagger * I) / FMath::Max(FlightDuration, KINDA_SMALL_NUMBER), 0.f, 1.f);
	const float Alpha = A * A * (3.f - 2.f * A);

	const FTransform ScrollTransform(Scroll->GetComponentRotation(), Scroll->GetComponentLocation());
	const FVector Start = ScrollTransform.TransformPosition(StartLocs[Index]);
	const FVector End = Door->GetComponentTransform().TransformPosition(SlotLocal[Index]);
	const FVector Wander(
		FMath::Sin(T * 2.9f + I * 1.7f) + 0.5f * FMath::Sin(T * 6.1f + I * 3.1f),
		FMath::Sin(T * 2.3f + I * 2.9f) + 0.5f * FMath::Sin(T * 5.3f + I * 1.3f),
		FMath::Sin(T * 3.3f + I * 0.9f) + 0.5f * FMath::Sin(T * 7.1f + I * 2.3f));
	const float Amplitude = WanderAmplitude * FMath::Sin(3.14159f * A) + 2.5f * (1.f - A);
	Rune->SetWorldLocation(FMath::Lerp(Start, End, Alpha) + Wander * Amplitude);

	const FRotator From = Scroll->GetComponentRotation();
	const FRotator Delta = (Door->GetComponentRotation() - From).GetNormalized();
	Rune->SetWorldRotation(From + Delta * Alpha);

	const float Dissolved = FMath::Clamp(((T - DissolveStart) / FMath::Max(DissolveDuration, KINDA_SMALL_NUMBER)
		- (0.08f + 0.04f * I)) / 0.16f, 0.f, 1.f);
	const float Scale = (StartScale + (1.f - StartScale) * Alpha) * (1.f - 0.999f * Dissolved);
	Rune->SetWorldScale3D(FVector(Scale));
	Rune->SetVisibility(T >= LightGap * I);

	if (RuneMIDs.IsValidIndex(Index) && RuneMIDs[Index])
	{
		const float Glow = T > ImpactTime ? 10.f : 4.f + 3.f * FMath::Sin(T * 19.f + I * 5.3f);
		RuneMIDs[Index]->SetScalarParameterValue(TEXT("Glow"), Glow);
	}
}

/** Fissures, impact et dissolution de la porte. */
void ASFRuneDoor::UpdateDoorFX()
{
	if (DoorMID)
	{
		DoorMID->SetScalarParameterValue(TEXT("RingGlow"), FMath::Clamp((T - ImpactTime) / 0.8f, 0.f, 1.f));
		DoorMID->SetScalarParameterValue(TEXT("CrackProgress"),
			FMath::Clamp((T - CrackStart) / FMath::Max(CrackDuration, KINDA_SMALL_NUMBER), 0.f, 1.f));
		DoorMID->SetScalarParameterValue(TEXT("Dissolve"),
			FMath::Clamp((T - DissolveStart) / FMath::Max(DissolveDuration, KINDA_SMALL_NUMBER), 0.f, 1.f));
	}
	const USceneComponent* Door = SFFindComponent<USceneComponent>(this, TEXT("DoorMesh"));
	if (!Door)
	{
		return;
	}
	if (T >= ImpactTime && !bImpactDone)
	{
		bImpactDone = true;
		UGameplayStatics::PlaySoundAtLocation(this, ImpactSound, Door->GetComponentLocation());
	}
	if (T >= DissolveStart && !bDissolveFxDone)
	{
		bDissolveFxDone = true;
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, DissolveFX,
			Door->GetComponentLocation() + FVector(0.f, 0.f, 150.f));
	}
	if (T >= EndTime && !bFinished)
	{
		FinishSequence();
	}
}

/** Ouvre le passage et referme le parchemin. */
void ASFRuneDoor::FinishSequence()
{
	bFinished = true;
	bRunning = false;
	if (UStaticMeshComponent* Door = SFFindComponent<UStaticMeshComponent>(this, TEXT("DoorMesh")))
	{
		Door->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Door->SetVisibility(false, true);
	}
	if (IsValid(ScrollActor))
	{
		ScrollActor->CloseScrollAfterDoor();
	}
}
