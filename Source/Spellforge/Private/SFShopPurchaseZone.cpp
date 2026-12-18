#include "SFShopPurchaseZone.h"
#include "SFGameInstance.h"
#include "SFShopSphere.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"
#include "Kismet/GameplayStatics.h"

/** Crée le volume du cercle et le panneau de prix flottant. */
ASFShopPurchaseZone::ASFShopPurchaseZone()
{
	PrimaryActorTick.bCanEverTick = true;

	Zone = CreateDefaultSubobject<UBoxComponent>(TEXT("Zone"));
	RootComponent = Zone;
	Zone->SetBoxExtent(FVector(120.f, 120.f, 60.f));
	Zone->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Zone->SetGenerateOverlapEvents(true);

	TotalText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("TotalText"));
	TotalText->SetupAttachment(Zone);
	TotalText->SetHorizontalAlignment(EHTA_Center);
	TotalText->SetVerticalAlignment(EVRTA_TextCenter);
	TotalText->SetWorldSize(40.f);
	TotalText->SetTextRenderColor(FColor(255, 215, 90));
	TotalText->SetText(FText::GetEmpty());
}

/** Event : branche la détection des sphères et initialise le texte. */
void ASFShopPurchaseZone::BeginPlay()
{
	Super::BeginPlay();
	Zone->OnComponentBeginOverlap.AddUniqueDynamic(this, &ASFShopPurchaseZone::OnZoneBeginOverlap);
	Zone->OnComponentEndOverlap.AddUniqueDynamic(this, &ASFShopPurchaseZone::OnZoneEndOverlap);
	TotalText->SetRelativeLocation(FVector(0.f, 0.f, TotalHeight));
	RefreshTotalText();
}

/** Event : une sphère entre dans le cercle. */
void ASFShopPurchaseZone::OnZoneBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ASFShopSphere* Sphere = Cast<ASFShopSphere>(OtherActor);
	if (!Sphere)
	{
		return;
	}
	SpheresInZone.AddUnique(Sphere);
	// Dans le cercle, la sphère ne s'évapore plus.
	Sphere->SetInPurchaseZone(true);
	RefreshTotalText();
}

/** Event : une sphère sort du cercle. */
void ASFShopPurchaseZone::OnZoneEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	ASFShopSphere* Sphere = Cast<ASFShopSphere>(OtherActor);
	if (!Sphere)
	{
		return;
	}
	SpheresInZone.Remove(Sphere);
	Sphere->SetInPurchaseZone(false);
	RefreshTotalText();
}

/** Somme à payer : prix des sphères non payées présentes dans le cercle. */
int32 ASFShopPurchaseZone::GetUnpaidTotal() const
{
	int32 Total = 0;
	for (const TWeakObjectPtr<ASFShopSphere>& Sphere : SpheresInZone)
	{
		if (Sphere.IsValid() && !Sphere->bPaid)
		{
			Total += Sphere->Price;
		}
	}
	return Total;
}

/** Tente de payer : débite l'argent et marque toutes les sphères non payées du cercle comme payées. */
ESFShopPayResult ASFShopPurchaseZone::TryPay()
{
	// On travaille sur une copie : le paiement d'une potion détruit la sphère et modifie la liste.
	TArray<ASFShopSphere*> ToPay;
	for (const TWeakObjectPtr<ASFShopSphere>& Sphere : SpheresInZone)
	{
		if (Sphere.IsValid() && !Sphere->bPaid)
		{
			ToPay.Add(Sphere.Get());
		}
	}
	if (ToPay.IsEmpty())
	{
		return ESFShopPayResult::NothingToPay;
	}

	USFGameInstance* Game = Cast<USFGameInstance>(UGameplayStatics::GetGameInstance(this));
	const int32 Total = GetUnpaidTotal();
	if (!Game || Game->Money < Total)
	{
		return ESFShopPayResult::NotEnoughMoney;
	}

	Game->MoneySubtract(Total);
	for (ASFShopSphere* Sphere : ToPay)
	{
		Sphere->MarkPaid();
	}
	SpheresInZone.RemoveAll([](const TWeakObjectPtr<ASFShopSphere>& Sphere) { return !Sphere.IsValid(); });
	RefreshTotalText();
	return ESFShopPayResult::Paid;
}

/** Met à jour le texte du total (masqué quand il n'y a rien à payer). */
void ASFShopPurchaseZone::RefreshTotalText()
{
	const int32 Total = GetUnpaidTotal();
	TotalText->SetText(Total > 0 ? FText::AsNumber(Total) : FText::GetEmpty());
}

/** Event : oriente le prix flottant vers la caméra du joueur. */
void ASFShopPurchaseZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!Camera)
	{
		return;
	}
	// Le texte regarde toujours le joueur, sans pencher (rotation sur l'axe vertical uniquement).
	const FVector ToCamera = Camera->GetCameraLocation() - TotalText->GetComponentLocation();
	const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(ToCamera.Y, ToCamera.X));
	TotalText->SetWorldRotation(FRotator(0.f, Yaw, 0.f));
	// Les sphères détruites hors du cercle (VoidTrashCan, bris) ne doivent plus compter.
	SpheresInZone.RemoveAll([](const TWeakObjectPtr<ASFShopSphere>& Sphere) { return !Sphere.IsValid(); });
	RefreshTotalText();
}
