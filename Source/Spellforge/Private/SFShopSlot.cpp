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

/** Copie dans l'emplacement la ligne de la table qui vise son étage, son étagère, sa rangée et sa place. */
bool ASFShopSlot::ApplyTableRow()
{
	if (!UsesTable())
	{
		return false;
	}
	bool bFound = false;
	for (const FName RowName : ShopTable->GetRowNames())
	{
		const FSFShopItemRow* Item = ShopTable->FindRow<FSFShopItemRow>(RowName, TEXT("ShopSlot"));
		if (!Item || Item->Floor != ShopFloor || Item->Shelf != Shelf || Item->Row != Row || Item->Place != Place)
		{
			continue;
		}
		if (bFound)
		{
			// Deux articles au même endroit : le premier de la table gagne, l'autre est signalé.
			UE_LOG(LogTemp, Warning, TEXT("Boutique : '%s' vise la meme place que '%s', il est ignore."), *RowName.ToString(), *SlotId.ToString());
			continue;
		}
		bFound = true;
		SlotId = RowName;
		ItemName = Item->ItemName;
		Price = Item->Price;
		ItemClass = Item->ItemClass;
		MiniatureMesh = Item->MiniatureMesh;
		Requirements = Item->Requirements;
		ObjectiveOreType = NAME_None;
		bPotion = Item->bPotion;
		UpgradeId = Item->UpgradeId;
		CauldronOrder = Item->CauldronOrder;
	}
	return bFound;
}

/** Event : lit l'état mémorisé (le déblocage par objectif est piloté par la trémie). */
void ASFShopSlot::BeginPlay()
{
	Super::BeginPlay();
	USFShopSubsystem* Shop = GetGameInstance()->GetSubsystem<USFShopSubsystem>();
	if (!Shop)
	{
		return;
	}
	// Avec la table : une place sans article reste vide et inactive.
	if (UsesTable() && !ApplyTableRow())
	{
		bEmpty = true;
		SlotId = NAME_None;
		Requirements.Reset();
		ObjectiveOreType = NAME_None;
		SetActorTickEnabled(false);
		return;
	}
	// Sans objectif, ou déjà débloqué avant, l'article est là d'emblée (sans fumée).
	if (!HasObjective() || Shop->IsSlotUnlocked(SlotId))
	{
		Unlock(false);
	}
}

/** Exigences effectives de l'objectif : Requirements, sinon l'exigence unique du raccourci, sinon aucune. */
TArray<FSFShopRequirement> ASFShopSlot::GetEffectiveRequirements() const
{
	if (Requirements.Num() > 0)
	{
		return Requirements;
	}
	TArray<FSFShopRequirement> Single;
	if (!ObjectiveOreType.IsNone())
	{
		FSFShopRequirement Req;
		Req.OreType = ObjectiveOreType;
		Req.Quantity = FMath::Max(ObjectiveQuantity, 1);
		Req.MinPurity = 0;
		Single.Add(Req);
	}
	return Single;
}

/** Vrai si un objectif de livraison est nécessaire pour débloquer l'article. */
bool ASFShopSlot::HasObjective() const
{
	return Requirements.Num() > 0 || !ObjectiveOreType.IsNone();
}

/** Objectif atteint : débloque l'article avec fumée et son (appelé par la trémie). */
void ASFShopSlot::CompleteObjective()
{
	if (!bUnlocked && !bEmpty)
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
