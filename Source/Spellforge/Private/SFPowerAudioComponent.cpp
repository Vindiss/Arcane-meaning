#include "SFPowerAudioComponent.h"
#include "SFBuildBase.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"

USFPowerAudioComponent::USFPowerAudioComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void USFPowerAudioComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const ASFBuildBase* Build = Cast<ASFBuildBase>(GetOwner());
	if (!Build)
	{
		return;
	}
	// Déjà allumée au début de la partie : la boucle démarre, sans bruit d'allumage.
	if (!bStarted)
	{
		bStarted = true;
		bWasActive = Build->bIsActive;
	}
	// Rangée dans le sac spatial, la construction se tait.
	const bool bAudible = !Build->IsHidden();
	if (Build->bIsActive != bWasActive)
	{
		bWasActive = Build->bIsActive;
		if (bAudible)
		{
			UGameplayStatics::PlaySoundAtLocation(this, bWasActive ? OnSound : OffSound, Build->GetActorLocation(),
				FRotator::ZeroRotator, Volume, 1.f, 0.f, Attenuation);
		}
	}
	const bool bLoop = Build->bIsActive && bAudible;
	if (bLoop && !IsValid(Loop))
	{
		Loop = UGameplayStatics::SpawnSoundAttached(LoopSound, Build->GetRootComponent(), NAME_None,
			FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true, LoopVolume, 1.f, 0.f,
			Attenuation, nullptr, false);
		if (Loop)
		{
			Loop->FadeIn(0.4f, 1.f);
		}
	}
	else if (!bLoop && IsValid(Loop))
	{
		Loop->FadeOut(0.3f, 0.f);
		Loop = nullptr;
	}
}

void USFPowerAudioComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(Loop))
	{
		Loop->Stop();
	}
	Super::EndPlay(EndPlayReason);
}
