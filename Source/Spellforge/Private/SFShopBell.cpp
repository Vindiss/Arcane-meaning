#include "SFShopBell.h"
#include "SFShopPurchaseZone.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

/** Crée le mesh de la clochette (à renseigner) ; elle n'est pas ramassable. */
ASFShopBell::ASFShopBell()
{
	// Racine neutre : le mesh balancé est un enfant, pour ne pas toucher à la rotation de l'acteur placé.
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	UStaticMeshComponent* Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMesh"));
	Body->SetupAttachment(RootComponent);
	bGrabable = false;
}

/** Event : le joueur actionne la clochette (touche d'activation) ; tente le paiement. */
void ASFShopBell::ToggleOnOff()
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (!LinkedZone || Now - LastRingTime < Cooldown)
	{
		return;
	}
	LastRingTime = Now;

	USoundBase* Sound = nullptr;
	switch (LinkedZone->TryPay())
	{
	case ESFShopPayResult::Paid:
		Sound = RingSound;
		// La clochette se balance seulement quand le paiement est accepté.
		SwingElapsed = 0.f;
		break;
	case ESFShopPayResult::NotEnoughMoney:
		Sound = DenySound;
		break;
	default:
		Sound = EmptySound;
		break;
	}
	UGameplayStatics::PlaySoundAtLocation(this, Sound, GetActorLocation());
}

/** Event : anime le balancement de la clochette. */
void ASFShopBell::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (SwingElapsed < 0.f)
	{
		return;
	}
	SwingElapsed += DeltaSeconds;
	constexpr float SwingDuration = 1.2f;
	UStaticMeshComponent* Body = GetItemMeshComponent();
	if (!Body)
	{
		return;
	}
	if (SwingElapsed >= SwingDuration)
	{
		// Retour au repos.
		Body->SetRelativeRotation(FRotator::ZeroRotator);
		SwingElapsed = -1.f;
		return;
	}
	// Oscillation amortie autour de l'axe avant du mesh.
	const float Decay = 1.f - SwingElapsed / SwingDuration;
	const float Roll = FMath::Sin(SwingElapsed * 22.f) * SwingAmplitude * Decay;
	Body->SetRelativeRotation(FRotator(0.f, 0.f, Roll));
}
