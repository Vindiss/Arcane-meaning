#include "SFMagicFan.h"
#include "SFComponentUtils.h"
#include "Components/ArrowComponent.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"

/** Event : le ventilateur est équipable. */
void ASFMagicFan::BeginPlay()
{
	Super::BeginPlay();
	bEquippable = true;
	RotationOffset = FRotator(0.f, -90.f, 0.f);
	LocationOffset = FVector::ZeroVector;
}

/** Event : sons et poussée des objets dans le souffle. */
void ASFMagicFan::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdateRunAudio();
	UpdateWindEffects();

	const UArrowComponent* Arrow = SFFindComponent<UArrowComponent>(this, TEXT("Arrow"));
	if (!bIsActive || !Arrow)
	{
		return;
	}
	TArray<UPrimitiveComponent*> Overlapping;
	GetOverlappingComponents(Overlapping);
	for (UPrimitiveComponent* Component : Overlapping)
	{
		if (Component == GetItemMeshComponent() || !Component->IsSimulatingPhysics())
		{
			continue;
		}
		const float Force = PushStrength * FVector::Dist(Component->GetComponentLocation(), GetActorLocation());
		Component->AddForce(Arrow->GetForwardVector() * Force);
		UKismetSystemLibrary::PrintString(this, FString::SanitizeFloat(Force), true, true,
			FLinearColor(0.f, 0.66f, 1.f), 2.f, TEXT("d"));
	}
}

/** Event : clic gauche quand le ventilateur est équipé, allume ou éteint. */
void ASFMagicFan::UseToolPrimary()
{
	bIsActive = !bIsActive;
	UKismetSystemLibrary::PrintString(this, bIsActive ? TEXT("Ventilo ON") : TEXT("Ventilo OFF"));
}

/** Allume ou coupe l'effet de vent (composant « WindVFX ») selon l'état du ventilateur. */
void ASFMagicFan::UpdateWindEffects()
{
	UActorComponent* Wind = SFFindComponent<UActorComponent>(this, TEXT("WindVFX"));
	if (Wind && bIsActive != Wind->IsActive())
	{
		if (bIsActive)
		{
			Wind->Activate(true);
		}
		else
		{
			Wind->Deactivate();
		}
	}
}

/** Joue les sons quand l'état change. */
void ASFMagicFan::UpdateRunAudio()
{
	if (bIsActive != bPrevActive)
	{
		UGameplayStatics::PlaySoundAtLocation(this, bIsActive ? PowerOnSound : PowerOffSound, GetActorLocation(),
			FRotator::ZeroRotator, 0.6f, 1.f, 0.f, MachineAttenuation);
		if (bIsActive)
		{
			RunAudio = UGameplayStatics::SpawnSoundAttached(LoopSound, GetItemMeshComponent(), NAME_None,
				FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true, 0.25f, 1.f, 0.f,
				MachineAttenuation);
		}
		else if (IsValid(RunAudio))
		{
			RunAudio->Stop();
		}
	}
	bPrevActive = bIsActive;
}
