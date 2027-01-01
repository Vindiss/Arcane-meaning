// Fill out your copyright notice in the Description page of Project Settings.


#include "SFSellCartLever.h"
#include "SFComponentUtils.h"
#include "SFSellCart.h"
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"

void ASFSellCartLever::BeginPlay()
{
	Super::BeginPlay();
	LeverArm = SFFindComponent<USceneComponent>(this, TEXT("LeverHandle"));
}

/** Event : anime le manche, tiré d'un coup sec puis ramené lentement. */
void ASFSellCartLever::Tick(float DeltaSeconds)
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

/** Event : appelle le chariot de vente à cet étage, ou l'envoie vendre s'il y est déjà. */
void ASFSellCartLever::ToggleOnOff()
{
	// Le levier doit être revenu au repos avant d'être tiré à nouveau.
	if (PullElapsed >= 0.f || !SellCart)
	{
		return;
	}
	const float CallHeight = GetActorLocation().Z + CallPositionOffset;
	// Un levier ne fait rien tant que le chariot de vente est en route.
	const bool bAccepted = SellCart->IsStoppedAt(CallHeight) ? SellCart->SendToSell() : SellCart->CallToHeight(CallHeight);
	if (!bAccepted)
	{
		return;
	}
	PullElapsed = 0.f;
	UGameplayStatics::PlaySoundAtLocation(this, PullSound, GetActorLocation(), FRotator::ZeroRotator, 0.8f, 1.f, 0.f,
		SoundAttenuation);
}
