// Fill out your copyright notice in the Description page of Project Settings.


#include "SFElevatorLever.h"
#include "SFComponentUtils.h"
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

void ASFElevatorLever::BeginPlay()
{
	Super::BeginPlay();
	LeverArm = SFFindComponent<USceneComponent>(this, TEXT("LeverHandle"));
	CurrentLocSelf = GetActorLocation();
}

/** Event : anime le manche, tiré d'un coup sec puis ramené lentement. */
void ASFElevatorLever::Tick(float DeltaSeconds)
{
	if (PullElapsed < 0.f || !LeverArm)
	{
		return;
	}
	PullElapsed += DeltaSeconds;

	float Alpha = 0.f;
	if (PullElapsed < PullTime)
	{
		// Accélère jusqu'à la butée.
		Alpha = FMath::Square(PullElapsed / PullTime);
	}
	else if (PullElapsed < PullTime + HoldTime)
	{
		Alpha = 1.f;
	}
	else if (PullElapsed < PullTime + HoldTime + ReturnTime)
	{
		Alpha = 1.f - FMath::SmoothStep(0.f, 1.f, (PullElapsed - PullTime - HoldTime) / ReturnTime);
	}
	else
	{
		PullElapsed = -1.f;
	}
	LeverArm->SetRelativeRotation(FRotator(FMath::Lerp(RestPitch, PulledPitch, Alpha), 0.f, 0.f));
}

void ASFElevatorLever::ToggleOnOff()
{
	// Le levier doit être revenu au repos avant d'être tiré à nouveau.
	if (PullElapsed >= 0.f)
	{
		return;
	}
	PullElapsed = 0.f;
	UGameplayStatics::PlaySoundAtLocation(this, PullSound, GetActorLocation(), FRotator::ZeroRotator, 0.8f, 1.f, 0.f,
		SoundAttenuation);

	UKismetSystemLibrary::PrintString(this, TEXT("Call Elevator!"));
	CurrentLocElevator = Elevator->GetActorLocation();
	Elevator->SetActorLocation(FVector(CurrentLocElevator.X, CurrentLocElevator.Y, CurrentLocSelf.Z + CallPositionOffset));
}
