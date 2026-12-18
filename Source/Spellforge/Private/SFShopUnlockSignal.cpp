#include "SFShopUnlockSignal.h"
#include "Engine/GameInstance.h"
#include "SFCharacter.h"
#include "SFShopSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"

/** Crée le support (mesh à renseigner), la lumière et la zone d'acquittement. */
ASFShopUnlockSignal::ASFShopUnlockSignal()
{
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	RootComponent = Body;

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Body);
	Light->SetRelativeLocation(FVector(0.f, 0.f, 40.f));
	Light->SetLightColor(FLinearColor(1.f, 0.75f, 0.25f));
	Light->SetIntensity(0.f);
	Light->SetVisibility(false);

	AckVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("AckVolume"));
	AckVolume->SetupAttachment(Body);
	AckVolume->SetBoxExtent(FVector(150.f, 150.f, 150.f));
	AckVolume->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	AckVolume->SetGenerateOverlapEvents(true);
}

/** Event : écoute les déblocages d'emplacements. */
void ASFShopUnlockSignal::BeginPlay()
{
	Super::BeginPlay();
	if (USFShopSubsystem* Shop = GetGameInstance()->GetSubsystem<USFShopSubsystem>())
	{
		Shop->OnSlotUnlocked.AddUniqueDynamic(this, &ASFShopUnlockSignal::OnSlotUnlocked);
	}
	AckVolume->OnComponentBeginOverlap.AddUniqueDynamic(this, &ASFShopUnlockSignal::OnAckBeginOverlap);
}

/** Event : se désabonne des déblocages. */
void ASFShopUnlockSignal::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const UGameInstance* Game = GetGameInstance())
	{
		if (USFShopSubsystem* Shop = Game->GetSubsystem<USFShopSubsystem>())
		{
			Shop->OnSlotUnlocked.RemoveDynamic(this, &ASFShopUnlockSignal::OnSlotUnlocked);
		}
	}
	Super::EndPlay(EndPlayReason);
}

/** Event : un emplacement vient d'être débloqué ; allume le signal. */
void ASFShopUnlockSignal::OnSlotUnlocked(FName SlotId)
{
	SetLit(true);
}

/** Event : le joueur entre dans la zone d'acquittement (porte de la boutique) ; éteint le signal. */
void ASFShopUnlockSignal::OnAckBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (Cast<ASFCharacter>(OtherActor))
	{
		SetLit(false);
	}
}

/** Allume ou éteint la lumière. */
void ASFShopUnlockSignal::SetLit(bool bInLit)
{
	bLit = bInLit;
	Light->SetIntensity(bInLit ? LitIntensity : 0.f);
	Light->SetVisibility(bInLit);
}
