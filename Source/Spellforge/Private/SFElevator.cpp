#include "SFElevator.h"
#include "SFComponentUtils.h"
#include "SFGameInstance.h"
#include "SFIngotBase.h"
#include "SFMineralBase.h"
#include "Components/ShapeComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TimelineComponent.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

/** Active le Tick. */
ASFElevator::ASFElevator()
{
	PrimaryActorTick.bCanEverTick = true;
	MoveTimeline = CreateDefaultSubobject<UTimelineComponent>(TEXT("MoveTimeline"));
}

/** Event : construit la chaîne. */
void ASFElevator::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (!ChainMesh || !GetRootComponent())
	{
		return;
	}
	FVector Location = ChainLocation;
	for (int32 Index = 0; Index <= 50; ++Index)
	{
		Location += FVector(0.f, 0.f, 75.f);
		UStaticMeshComponent* Link = NewObject<UStaticMeshComponent>(this);
		Link->CreationMethod = EComponentCreationMethod::UserConstructionScript;
		Link->SetStaticMesh(ChainMesh);
		for (int32 Slot = 0; Slot < ChainMaterials.Num(); ++Slot)
		{
			Link->SetMaterial(Slot, ChainMaterials[Slot]);
		}
		Link->SetCollisionProfileName(ChainCollisionProfile);
		Link->SetCastShadow(bChainCastShadow);
		Link->SetupAttachment(GetRootComponent());
		Link->SetRelativeLocation(Location);
		Link->RegisterComponent();
	}
}


/** Event : branche la zone de chargement et prépare la lecture du trajet. */
void ASFElevator::BeginPlay()
{
	Super::BeginPlay();
	if (UShapeComponent* Box = SFFindComponent<UShapeComponent>(this, TEXT("Box")))
	{
		Box->OnComponentBeginOverlap.AddUniqueDynamic(this, &ASFElevator::OnBoxBeginOverlap);
		Box->OnComponentEndOverlap.AddUniqueDynamic(this, &ASFElevator::OnBoxEndOverlap);
	}

	UCurveFloat* Curve = MoveEaseCurve;
	if (!Curve)
	{
		// Sans courbe, départ et arrivée progressifs : tangentes nulles aux deux bouts.
		Curve = NewObject<UCurveFloat>(this);
		const FKeyHandle Start = Curve->FloatCurve.AddKey(0.f, 0.f);
		const FKeyHandle End = Curve->FloatCurve.AddKey(1.f, 1.f);
		for (const FKeyHandle& Handle : { Start, End })
		{
			Curve->FloatCurve.SetKeyInterpMode(Handle, RCIM_Cubic);
			Curve->FloatCurve.SetKeyTangentMode(Handle, RCTM_User);
			FRichCurveKey& Key = Curve->FloatCurve.GetKey(Handle);
			Key.ArriveTangent = 0.f;
			Key.LeaveTangent = 0.f;
		}
	}
	FOnTimelineFloat Update;
	Update.BindDynamic(this, &ASFElevator::OnMoveUpdate);
	FOnTimelineEvent Finished;
	Finished.BindDynamic(this, &ASFElevator::OnMoveFinished);
	MoveTimeline->AddInterpFloat(Curve, Update);
	MoveTimeline->SetTimelineFinishedFunc(Finished);
	MoveTimeline->SetTimelineLength(1.f);
	MoveTimeline->SetLooping(false);
}

/** Event : compte les lingots qui refroidissent quand l'ascenseur est à l'arrêt. */
void ASFElevator::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bMoving)
	{
		CountCooledIngots();
		UpdateAutoSell(DeltaSeconds);
	}
}

/** Départ automatique quand le chargement est complet ou n'augmente plus. */
void ASFElevator::UpdateAutoSell(float DeltaSeconds)
{
	if (!bAutoSell)
	{
		return;
	}
	const int32 Count = GetLoadCount();
	SinceLoadChanged = Count == LastLoadCount ? SinceLoadChanged + DeltaSeconds : 0.f;
	LastLoadCount = Count;
	if (ItemsInElevator.Num() >= AutoSellCount || (HasItemsToSell() && SinceLoadChanged >= AutoSellDelay))
	{
		SinceLoadChanged = 0.f;
		SendToSell();
	}
}

/** Event : avance l'ascenseur selon la progression du trajet. */
void ASFElevator::OnMoveUpdate(float Alpha)
{
	FVector Location = GetActorLocation();
	Location.Z = FMath::Lerp(MoveStartZ, MoveTargetZ, Alpha);
	SetActorLocation(Location);
}

/** Event : le trajet est terminé. */
void ASFElevator::OnMoveFinished()
{
	FVector Location = GetActorLocation();
	Location.Z = MoveTargetZ;
	SetActorLocation(Location);
	bMoving = false;
	if (bSellOnArrival)
	{
		bSellOnArrival = false;
		// Le retour relance la lecture : on attend la fin de l'image en cours pour ne pas la relancer depuis son propre événement.
		GetWorldTimerManager().SetTimerForNextTick(this, &ASFElevator::ElevatorMechanic);
	}
	else
	{
		ReleaseRiders();
	}
}

/** Event : un minerai ou un lingot entre dans l'ascenseur. */
void ASFElevator::OnBoxBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (ASFIngotBase* Ingot = Cast<ASFIngotBase>(OtherActor))
	{
		// Un lingot chaud n'a pas encore de valeur : il attend d'avoir refroidi.
		if (Ingot->bHot)
		{
			HotIngots.AddUnique(Ingot);
			return;
		}
		ItemAdded(Ingot);
	}
	else if (ASFMineralBase* Mineral = Cast<ASFMineralBase>(OtherActor))
	{
		ItemAdded(Mineral);
	}
}

/** Event : un minerai ou un lingot sort de l'ascenseur. */
void ASFElevator::OnBoxEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	ASFItemBase* Item = Cast<ASFItemBase>(OtherActor);
	// Un minerai a plusieurs composants : il ne sort que quand plus aucun ne touche la zone.
	if (!Item || (!Item->IsActorBeingDestroyed() && OverlappedComp->IsOverlappingActor(Item)))
	{
		return;
	}
	// Pendant un trajet le chargement est attaché : il ne sort pas vraiment de la zone.
	if (bMoving && Riders.Contains(Item))
	{
		return;
	}
	HotIngots.Remove(Cast<ASFIngotBase>(Item));
	if (ItemsInElevator.Contains(Item))
	{
		UGameplayStatics::PlaySound2D(this, FailureSound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
		ItemRemoved(Item);
	}
}

/** Vrai si l'ascenseur est à l'arrêt à cette altitude. */
bool ASFElevator::IsStoppedAt(float Height, float Tolerance) const
{
	return !bMoving && FMath::Abs(GetActorLocation().Z - Height) <= Tolerance;
}

/** Vrai si au moins un objet est prêt à être vendu. */
bool ASFElevator::HasItemsToSell() const
{
	for (const ASFItemBase* Item : ItemsInElevator)
	{
		if (IsValid(Item))
		{
			return true;
		}
	}
	return false;
}

/** Appelle l'ascenseur à cette altitude. */
bool ASFElevator::CallToHeight(float Height)
{
	if (bMoving || IsStoppedAt(Height))
	{
		return false;
	}
	StartMove(Height, false);
	return true;
}

/** Envoie l'ascenseur vendre son chargement. */
bool ASFElevator::SendToSell()
{
	if (bMoving || !HasItemsToSell())
	{
		return false;
	}
	ReturnZ = GetActorLocation().Z;
	StartMove(SellHeight, true);
	return true;
}

/** Lance un trajet vers cette altitude. */
void ASFElevator::StartMove(float TargetHeight, bool bSell)
{
	UGameplayStatics::PlaySound2D(this, MoveSound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
	AttachCargo();
	MoveStartZ = GetActorLocation().Z;
	MoveTargetZ = TargetHeight;
	const float Duration = FMath::Max(FMath::Abs(TargetHeight - MoveStartZ) / FMath::Max(MoveSpeed, 1.f), MinMoveDuration);
	bSellOnArrival = bSell;
	bMoving = true;
	// La lecture va de 0 à 1 en une seconde à vitesse normale : on la ralentit pour qu'elle dure Duration.
	MoveTimeline->SetPlayRate(1.f / Duration);
	MoveTimeline->PlayFromStart();
}

/** Attache le chargement à l'ascenseur pour le trajet. */
void ASFElevator::AttachCargo()
{
	TArray<AActor*> Cargo;
	GetOverlappingActors(Cargo, ASFItemBase::StaticClass());
	for (AActor* Actor : Cargo)
	{
		ASFItemBase* Item = Cast<ASFItemBase>(Actor);
		ASFIngotBase* Ingot = Cast<ASFIngotBase>(Actor);
		const bool bRider = Ingot && HotIngots.Contains(Ingot);
		if (!Item || (!bRider && !ItemsInElevator.Contains(Item)))
		{
			continue;
		}
		if (UStaticMeshComponent* Mesh = Item->GetItemMeshComponent())
		{
			Mesh->SetSimulatePhysics(false);
		}
		Item->AttachToActor(this, FAttachmentTransformRules::KeepWorldTransform);
		Riders.AddUnique(Item);
	}
}

/** Vend le chargement puis ramène l'ascenseur à son étage. */
void ASFElevator::ElevatorMechanic()
{
	TArray<TObjectPtr<ASFItemBase>> ToSell = ItemsInElevator;
	ItemsInElevator.Empty();
	USFGameInstance* Game = Cast<USFGameInstance>(GetGameInstance());
	for (ASFItemBase* Item : ToSell)
	{
		if (!IsValid(Item))
		{
			continue;
		}
		if (Game)
		{
			if (const ASFMineralBase* Mineral = Cast<ASFMineralBase>(Item))
			{
				Game->MoneyAdd(FMath::TruncToInt(Mineral->Value));
			}
			else if (const ASFIngotBase* Ingot = Cast<ASFIngotBase>(Item))
			{
				Game->MoneyAdd(FMath::RoundToInt(Ingot->FinalVal));
			}
		}
		UGameplayStatics::PlaySound2D(this, MoneySound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
		Riders.Remove(Item);
		Item->Destroy();
	}
	StartMove(ReturnZ, false);
}

/** Compte les lingots qui ont refroidi dans l'ascenseur. */
void ASFElevator::CountCooledIngots()
{
	for (int32 Index = HotIngots.Num() - 1; Index >= 0; --Index)
	{
		ASFIngotBase* Ingot = HotIngots[Index].Get();
		if (!Ingot || !Ingot->bHot)
		{
			HotIngots.RemoveAt(Index);
			if (Ingot)
			{
				ItemAdded(Ingot);
			}
		}
	}
}

/** Rend leur physique aux objets qui ont fait le trajet. */
void ASFElevator::ReleaseRiders()
{
	for (const TWeakObjectPtr<ASFItemBase>& Rider : Riders)
	{
		if (ASFItemBase* Item = Rider.Get())
		{
			Item->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
			if (UStaticMeshComponent* Mesh = Item->GetItemMeshComponent())
			{
				Mesh->SetSimulatePhysics(true);
				// Sans cela, le corps garde la vitesse du trajet et traverse le wagonnet.
				Mesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
				Mesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
			}
		}
	}
	Riders.Empty();
}

/** Ajoute un minerai ou un lingot refroidi au chargement. */
void ASFElevator::ItemAdded(ASFItemBase* Item)
{
	if (ItemsInElevator.Contains(Item))
	{
		return;
	}
	ItemsInElevator.Add(Item);
	UGameplayStatics::PlaySound2D(this, SuccessSound, 1.f, 1.f, 0.f, nullptr, nullptr, true);
}

/** Retire un objet du chargement. */
void ASFElevator::ItemRemoved(ASFItemBase* Item)
{
	ItemsInElevator.RemoveSingle(Item);
}
