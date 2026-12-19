#include "SFShopSlot.h"
#include "Engine/GameInstance.h"
#include "SFShopSphere.h"
#include "SFShopSubsystem.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"

/** Crée la racine et le présentoir (nom et prix). */
ASFShopSlot::ASFShopSlot()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	LabelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelText"));
	LabelText->SetupAttachment(RootComponent);
	LabelText->SetRelativeLocation(FVector(0.f, 0.f, -20.f));
	LabelText->SetHorizontalAlignment(EHTA_Center);
	LabelText->SetWorldSize(10.f);
	LabelText->SetVisibility(false);
	SphereClass = ASFShopSphere::StaticClass();
}

/** Event : lit l'état mémorisé et écoute les livraisons de minerais. */
void ASFShopSlot::BeginPlay()
{
	Super::BeginPlay();
	USFShopSubsystem* Shop = GetGameInstance()->GetSubsystem<USFShopSubsystem>();
	if (!Shop)
	{
		return;
	}
	Shop->OnOreDelivered.AddUniqueDynamic(this, &ASFShopSlot::OnOreDelivered);

	// Sans objectif, ou déjà débloqué avant, l'article est là d'emblée (sans fumée).
	if (ObjectiveOreType.IsNone() || Shop->IsSlotUnlocked(SlotId)
		|| Shop->GetDelivered(ObjectiveOreType) >= ObjectiveQuantity)
	{
		Unlock(false);
	}
}

/** Event : se désabonne des livraisons. */
void ASFShopSlot::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const UGameInstance* Game = GetGameInstance())
	{
		if (USFShopSubsystem* Shop = Game->GetSubsystem<USFShopSubsystem>())
		{
			Shop->OnOreDelivered.RemoveDynamic(this, &ASFShopSlot::OnOreDelivered);
		}
	}
	Super::EndPlay(EndPlayReason);
}

/** Event : des minerais ont été livrés ; débloque l'article si l'objectif est atteint. */
void ASFShopSlot::OnOreDelivered(FName OreType, int32 TotalForType)
{
	if (!bUnlocked && OreType == ObjectiveOreType && TotalForType >= ObjectiveQuantity)
	{
		Unlock(true);
	}
}

/** Vrai si la potion de cet emplacement a déjà été achetée. */
bool ASFShopSlot::IsPotionAlreadyBought() const
{
	const USFShopSubsystem* Shop = GetGameInstance()->GetSubsystem<USFShopSubsystem>();
	return bPotion && Shop && Shop->IsUpgradeBought(UpgradeId);
}

/** Débloque l'article : affiche le présentoir et fait apparaître la sphère (fumée et son si demandé). */
void ASFShopSlot::Unlock(bool bAnimate)
{
	bUnlocked = true;
	if (USFShopSubsystem* Shop = GetGameInstance()->GetSubsystem<USFShopSubsystem>())
	{
		// Le signal près du parchemin n'est prévenu que pour un déblocage « vivant ».
		Shop->MarkSlotUnlocked(SlotId, bAnimate);
	}
	if (IsPotionAlreadyBought())
	{
		// Achat unique déjà fait : l'emplacement reste vide.
		return;
	}
	// Présentoir : nom et prix (rien n'est affiché tant que l'article n'est pas débloqué).
	LabelText->SetText(FText::Format(NSLOCTEXT("SFShop", "SlotLabel", "{0}\n{1}"), ItemName, FText::AsNumber(Price)));
	LabelText->SetVisibility(true);
	SpawnSphere();
	if (bAnimate)
	{
		if (SmokeEffect)
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, SmokeEffect, GetActorLocation());
		}
		UGameplayStatics::PlaySoundAtLocation(this, AppearSound, GetActorLocation());
	}
}

/** Crée une sphère sur l'emplacement. */
void ASFShopSlot::SpawnSphere()
{
	if (!SphereClass)
	{
		return;
	}
	// Création différée : l'article est renseigné avant que la sphère ne démarre.
	const FTransform Transform(GetActorRotation(), GetActorLocation() + FVector(0.f, 0.f, SpawnHeightOffset));
	ASFShopSphere* Sphere = GetWorld()->SpawnActorDeferred<ASFShopSphere>(SphereClass, Transform, this, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Sphere)
	{
		return;
	}
	Sphere->InitSphere(ItemClass, Price, bPotion, UpgradeId, MiniatureMesh);
	Sphere->FinishSpawning(Transform);
	Sphere->PinToShelf(Transform); // Elle reste posée sur l'étagère jusqu'à ce que le joueur la prenne.
	CurrentSphere = Sphere;
}

/** Event : fournit une nouvelle sphère quand le joueur a pris la précédente. */
void ASFShopSlot::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bUnlocked)
	{
		return;
	}
	if (IsPotionAlreadyBought())
	{
		// Potion achetée : l'emplacement se vide et le présentoir s'éteint.
		LabelText->SetVisibility(false);
		return;
	}

	const bool bTaken = !CurrentSphere.IsValid()
		|| FVector::Dist(CurrentSphere->GetActorLocation(), GetActorLocation()) > TakenDistance;
	if (!bTaken)
	{
		RespawnTimer = -1.f;
		return;
	}
	// Prélèvement illimité : une nouvelle sphère revient après un court délai.
	if (RespawnTimer < 0.f)
	{
		RespawnTimer = RespawnDelay;
	}
	RespawnTimer -= DeltaSeconds;
	if (RespawnTimer <= 0.f)
	{
		RespawnTimer = -1.f;
		SpawnSphere();
	}
}
