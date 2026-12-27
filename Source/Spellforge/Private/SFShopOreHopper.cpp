#include "SFShopOreHopper.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "SFCharacter.h"
#include "SFMineralBase.h"
#include "SFShopOreScreenWidget.h"
#include "SFShopSlot.h"
#include "SFShopSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/RotatingMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "TimerManager.h"

/** Crée le chaudron (mesh à renseigner), la boule, l'écran UI et le volume de livraison. */
ASFShopOreHopper::ASFShopOreHopper()
{
	// Le Tick ne tourne que tant que la boule doit clignoter.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	RootComponent = Body;

	// Liquide violet dans l'ouverture du chaudron (dessus à 88,5 cm), en rotation continue.
	Liquid = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Liquid"));
	Liquid->SetupAttachment(Body);
	Liquid->SetRelativeLocation(FVector(0.f, 0.f, 88.5f));
	// Le disque (rayon 58 cm) est réduit pour tenir dans le bol (rayon intérieur environ 52 cm jusqu'à 52 cm de haut) ;
	// la hauteur du liquide se règle avec la position Z relative du composant (entre 52 et 90 cm).
	Liquid->SetRelativeScale3D(FVector(0.9f, 0.9f, 1.f));
	Liquid->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Liquid->SetCastShadow(false);

	// Rotation autour de l'axe vertical : le yaw d'Unreal est horaire vu de dessus, donc négatif = sens inverse des aiguilles.
	LiquidSpin = CreateDefaultSubobject<URotatingMovementComponent>(TEXT("LiquidSpin"));
	LiquidSpin->SetUpdatedComponent(Liquid);
	LiquidSpin->RotationRate = FRotator(0.f, -40.f, 0.f);

	// Boule au sommet du panneau (positions par défaut du mesh SM_Kit_OreCauldron, réglables dans le Blueprint).
	Orb = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Orb"));
	Orb->SetupAttachment(Body);
	Orb->SetRelativeLocation(FVector(0.f, -89.f, 222.f));
	Orb->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Écran du panneau : 130 x 80 cm, incliné comme le panneau (8 degrés vers l'arrière), face au joueur (+Y).
	ScreenWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("ScreenWidget"));
	ScreenWidget->SetupAttachment(Body);
	ScreenWidget->SetRelativeLocation(FVector(0.f, -79.2f, 155.4f));
	ScreenWidget->SetRelativeRotation(FRotator(8.f, 90.f, 0.f));
	ScreenWidget->SetRelativeScale3D(FVector(0.1f));
	ScreenWidget->SetWidgetSpace(EWidgetSpace::World);
	ScreenWidget->SetDrawSize(FVector2D(1300.f, 800.f));
	ScreenWidget->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Volume de livraison dans l'ouverture du chaudron (rayon utile environ 58 cm, bord à 92 cm).
	DeliveryVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("DeliveryVolume"));
	DeliveryVolume->SetupAttachment(Body);
	DeliveryVolume->SetBoxExtent(FVector(50.f, 50.f, 25.f));
	DeliveryVolume->SetRelativeLocation(FVector(0.f, 0.f, 95.f));
	DeliveryVolume->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	DeliveryVolume->SetGenerateOverlapEvents(true);
}

/** Event : branche la détection des minerais, crée le matériau de la boule et écoute les déblocages. */
void ASFShopOreHopper::BeginPlay()
{
	Super::BeginPlay();
	DeliveryVolume->OnComponentBeginOverlap.AddUniqueDynamic(this, &ASFShopOreHopper::OnDeliveryBeginOverlap);

	// Matériau dynamique de la boule, pour piloter son émission sans toucher au chaudron.
	if (Orb && Orb->GetStaticMesh())
	{
		OrbMaterial = Orb->CreateAndSetMaterialInstanceDynamic(OrbMaterialIndex);
	}
	ApplyOrbIntensity(OrbIdleIntensity);

	if (UGameInstance* GI = GetGameInstance())
	{
		if (USFShopSubsystem* Shop = GI->GetSubsystem<USFShopSubsystem>())
		{
			Shop->OnSlotUnlocked.AddUniqueDynamic(this, &ASFShopOreHopper::OnSlotUnlockedHandler);
		}
	}
	// Les emplacements lisent leur état mémorisé dans leur propre BeginPlay : premier calcul légèrement différé.
	GetWorldTimerManager().SetTimer(InitialRefreshTimer, this, &ASFShopOreHopper::RefreshUnlockableState, 0.3f, false);
	LinkScreenWidget();
	// Le widget peut n'exister qu'un peu plus tard : seconde tentative après le premier calcul.
	FTimerHandle LinkTimer;
	GetWorldTimerManager().SetTimer(LinkTimer, this, &ASFShopOreHopper::LinkScreenWidget, 0.4f, false);
}

/** Relie le widget de l'écran à ce chaudron (le widget est créé par le composant ; on réessaie tant qu'il n'existe pas). */
void ASFShopOreHopper::LinkScreenWidget()
{
	if (USFShopOreScreenWidget* Screen = ScreenWidget ? Cast<USFShopOreScreenWidget>(ScreenWidget->GetWidget()) : nullptr)
	{
		Screen->SetHopper(this);
	}
}

/** Event : se désabonne des déblocages. */
void ASFShopOreHopper::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(InitialRefreshTimer);
	if (UGameInstance* GI = GetGameInstance())
	{
		if (USFShopSubsystem* Shop = GI->GetSubsystem<USFShopSubsystem>())
		{
			Shop->OnSlotUnlocked.RemoveDynamic(this, &ASFShopOreHopper::OnSlotUnlockedHandler);
		}
	}
	Super::EndPlay(EndPlayReason);
}

/** Event : fait clignoter la boule tant que des articles sont à débloquer. */
void ASFShopOreHopper::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Pulse = 0.5f + 0.5f * FMath::Sin(GetWorld()->GetTimeSeconds() * OrbPulseSpeed);
	ApplyOrbIntensity(FMath::Lerp(OrbMinIntensity, OrbMaxIntensity, Pulse));
}

/** Event : un article vient d'être débloqué ; recalcule l'état de la boule. */
void ASFShopOreHopper::OnSlotUnlockedHandler(FName SlotId)
{
	RefreshUnlockableState();
}

/** Emplacement dont l'objectif est en cours (le premier non débloqué de la liste), ou nul s'il n'en reste aucun. */
ASFShopSlot* ASFShopOreHopper::GetCurrentObjective() const
{
	for (ASFShopSlot* Slot : Objectives)
	{
		if (Slot && Slot->HasObjective() && !Slot->IsUnlocked())
		{
			return Slot;
		}
	}
	return nullptr;
}

/** Lignes à afficher à l'écran : les exigences de l'objectif en cours avec leur progression. */
TArray<FSFShopObjectiveEntry> ASFShopOreHopper::GetCurrentEntries() const
{
	TArray<FSFShopObjectiveEntry> Result;
	const ASFShopSlot* Current = GetCurrentObjective();
	const UGameInstance* GI = GetGameInstance();
	const USFShopSubsystem* Shop = GI ? GI->GetSubsystem<USFShopSubsystem>() : nullptr;
	if (!Current)
	{
		return Result;
	}
	const TArray<FSFShopRequirement> Reqs = Current->GetEffectiveRequirements();
	for (int32 i = 0; i < Reqs.Num(); ++i)
	{
		FSFShopObjectiveEntry Entry;
		Entry.SlotId = Current->SlotId;
		Entry.ItemName = Current->ItemName;
		Entry.OreType = Reqs[i].OreType;
		Entry.MinPurity = Reqs[i].MinPurity;
		Entry.Required = Reqs[i].Quantity;
		Entry.Delivered = Shop ? Shop->GetRequirementProgress(Current->SlotId, i) : 0;
		Entry.bUnlocked = false;
		Result.Add(Entry);
	}
	// Les lignes terminées passent en bas de la liste (tri stable : l'ordre d'origine est conservé dans chaque groupe).
	Result.StableSort([](const FSFShopObjectiveEntry& A, const FSFShopObjectiveEntry& B)
	{
		return (A.Delivered >= A.Required ? 1 : 0) < (B.Delivered >= B.Required ? 1 : 0);
	});
	return Result;
}

/** Remplit Objectives avec les emplacements de l'étage qui ont un objectif, triés par ordre chaudron. */
void ASFShopOreHopper::BuildObjectivesFromTable()
{
	if (bObjectivesBuilt || ShopFloor <= 0)
	{
		return;
	}
	bObjectivesBuilt = true;
	TArray<ASFShopSlot*> Found;
	TSet<FName> Placed;
	const UDataTable* Table = nullptr;
	for (TActorIterator<ASFShopSlot> It(GetWorld()); It; ++It)
	{
		if (It->ShopFloor != ShopFloor || !It->UsesTable())
		{
			continue;
		}
		Table = It->ShopTable;
		if (It->SlotId.IsNone())
		{
			continue;
		}
		Placed.Add(It->SlotId);
		if (It->HasObjective())
		{
			Found.Add(*It);
		}
	}
	Found.Sort([](const ASFShopSlot& A, const ASFShopSlot& B)
	{
		return A.GetCauldronOrder() != B.GetCauldronOrder() ? A.GetCauldronOrder() < B.GetCauldronOrder() : A.SlotId.LexicalLess(B.SlotId);
	});
	Objectives.Reset();
	Objectives.Append(Found);

	// Aide au réglage : signale les articles de cet étage dont la place n'existe pas dans le niveau.
	if (Table)
	{
		for (const FName RowName : Table->GetRowNames())
		{
			const FSFShopItemRow* Item = Table->FindRow<FSFShopItemRow>(RowName, TEXT("ShopHopper"));
			if (Item && Item->Floor == ShopFloor && !Placed.Contains(RowName))
			{
				UE_LOG(LogTemp, Warning, TEXT("Boutique : aucun emplacement libre pour '%s' (etage %d)."), *RowName.ToString(), ShopFloor);
			}
		}
	}
}

/** Cherche l'objectif en cours, met à jour le clignotement et prévient l'écran. */
void ASFShopOreHopper::RefreshUnlockableState()
{
	BuildObjectivesFromTable();
	const bool bAnyLocked = GetCurrentObjective() != nullptr;
	const bool bChanged = !bStateInitialized || bAnyLocked != bHasLockedSlots;
	bHasLockedSlots = bAnyLocked;
	bStateInitialized = true;

	// Clignote seulement s'il reste un objectif, sinon lueur fixe et faible.
	SetActorTickEnabled(bHasLockedSlots);
	if (!bHasLockedSlots)
	{
		ApplyOrbIntensity(OrbIdleIntensity);
	}
	if (bChanged)
	{
		OnUnlockableStateChanged(bHasLockedSlots);
	}
	OnObjectiveChanged.Broadcast();
}

/** Applique une intensité d'émission à la boule. */
void ASFShopOreHopper::ApplyOrbIntensity(float Intensity)
{
	if (OrbMaterial)
	{
		OrbMaterial->SetVectorParameterValue(OrbEmissiveParameter, OrbColor * Intensity);
	}
}

/** Event : un objet entre dans l'entonnoir ; un minerai est compté puis avalé. */
void ASFShopOreHopper::OnDeliveryBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ASFMineralBase* Ore = Cast<ASFMineralBase>(OtherActor);
	if (!Ore || Ore->IsActorBeingDestroyed())
	{
		return;
	}
	USFShopSubsystem* Shop = GetGameInstance()->GetSubsystem<USFShopSubsystem>();
	if (!Shop)
	{
		return;
	}
	// Sans type renseigné, le nom de la classe sert de type de minerai.
	const FName OreType = Ore->OreType.IsNone() ? Ore->GetClass()->GetFName() : Ore->OreType;
	const int32 Purity = Ore->Purity;

	// Seul l'objectif en cours compte ; une géode qui n'y sert à rien (mauvais type, trop pure peu, ou quota plein) reste là.
	ASFShopSlot* Current = GetCurrentObjective();
	if (!Current)
	{
		OnOreRejected(Ore);
		return;
	}
	const TArray<FSFShopRequirement> Reqs = Current->GetEffectiveRequirements();
	TArray<int32> Useful;
	for (int32 i = 0; i < Reqs.Num(); ++i)
	{
		if (Reqs[i].OreType == OreType && Purity >= Reqs[i].MinPurity
			&& Shop->GetRequirementProgress(Current->SlotId, i) < Reqs[i].Quantity)
		{
			Useful.Add(i);
		}
	}
	if (Useful.IsEmpty())
	{
		OnOreRejected(Ore);
		return;
	}

	// Le joueur ne doit pas garder en main un minerai que le chaudron avale.
	ASFCharacter* Player = Cast<ASFCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (Player && Player->GrabbedActor == Ore)
	{
		Player->ReleaseObject(false);
	}
	if (SwallowEffect)
	{
		// L'éclaboussure part de la surface du liquide, au centre du chaudron.
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, SwallowEffect, Liquid->GetComponentLocation() + FVector(0.f, 0.f, 2.f));
	}
	// Hauteur tirée au hasard à chaque minerai pour éviter la répétition.
	UGameplayStatics::PlaySoundAtLocation(this, SwallowSound, Ore->GetActorLocation(), SwallowVolume,
		FMath::FRandRange(SwallowPitchMin, SwallowPitchMax));
	Ore->Destroy();

	// La géode compte pour toutes les exigences qu'elle satisfait encore.
	for (const int32 Index : Useful)
	{
		Shop->AddRequirementProgress(Current->SlotId, Index, 1, Reqs[Index].Quantity);
	}
	// Objectif terminé quand toutes ses exigences sont remplies : l'article apparaît, le suivant s'ouvre.
	bool bComplete = true;
	for (int32 i = 0; i < Reqs.Num(); ++i)
	{
		bComplete &= Shop->GetRequirementProgress(Current->SlotId, i) >= Reqs[i].Quantity;
	}
	if (bComplete)
	{
		Current->CompleteObjective();
	}
	RefreshUnlockableState();
}
