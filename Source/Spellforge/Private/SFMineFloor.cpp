#include "SFMineFloor.h"
#include "SFPortal.h"
#include "SFBuildBase.h"
#include "SFDepositV2.h"
#include "SFItemBase.h"
#include "Components/BoxComponent.h"
#include "Engine/Light.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	/** Décor qui n'est pas un StaticMeshActor ni une lumière (eau, gouttes). */
	const FName FloorSceneryTag(TEXT("SF.FloorScenery"));
	/** Décor partagé entre les étages (puits central). */
	const FName AlwaysVisibleTag(TEXT("SF.AlwaysVisible"));

	void SetContentHidden(AActor* Actor, bool bHide)
	{
		Actor->SetActorHiddenInGame(bHide);
		// Un cœur ne fait que s'animer dans son Tick ; les machines, elles, doivent continuer à travailler.
		if (Actor->IsA<ASFDepositV2>())
		{
			Actor->SetActorTickEnabled(!bHide);
		}
	}

	bool IsInBox(const UBoxComponent* Box, const FVector& Location)
	{
		const FVector Local = Box->GetComponentTransform().InverseTransformPosition(Location);
		const FVector Extent = Box->GetUnscaledBoxExtent();
		return FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z;
	}
}

ASFMineFloor::ASFMineFloor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;

	const auto MakeBox = [this](const TCHAR* Name, const FColor& Color)
	{
		UBoxComponent* Box = CreateDefaultSubobject<UBoxComponent>(Name);
		Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Box->SetGenerateOverlapEvents(false);
		Box->ShapeColor = Color;
		return Box;
	};
	Bounds = MakeBox(TEXT("Bounds"), FColor::Green);
	RootComponent = Bounds;
	ViewZone = MakeBox(TEXT("ViewZone"), FColor::Yellow);
	ViewZone->SetupAttachment(Bounds);
	ShaftViewZone = MakeBox(TEXT("ShaftViewZone"), FColor::Orange);
	ShaftViewZone->SetupAttachment(Bounds);
}

bool ASFMineFloor::ContainsLocation(const FVector& Location) const
{
	return IsInBox(Bounds, Location);
}

void ASFMineFloor::BeginPlay()
{
	Super::BeginPlay();
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Actor = *It;
		const bool bScenery = Actor->IsA<AStaticMeshActor>() || Actor->IsA<ALight>() || Actor->ActorHasTag(FloorSceneryTag);
		if (bScenery && !Actor->ActorHasTag(AlwaysVisibleTag) && !Actor->IsHidden()
			&& ContainsLocation(Actor->GetActorLocation()))
		{
			Scenery.Add(Actor);
		}
	}
}

void ASFMineFloor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	SetShown(ShouldBeShown());
	// Une machine peut produire, ou un objet tomber, dans un étage masqué.
	UntilContentsCheck -= DeltaSeconds;
	if (!bShown && UntilContentsCheck <= 0.f)
	{
		HideContents();
	}
}

void ASFMineFloor::HideContents()
{
	UntilContentsCheck = 0.5f;
	for (int32 Index = HiddenContents.Num() - 1; Index >= 0; --Index)
	{
		AActor* Actor = HiddenContents[Index].Get();
		if (!Actor || !ContainsLocation(Actor->GetActorLocation()))
		{
			if (Actor)
			{
				SetContentHidden(Actor, false);
			}
			HiddenContents.RemoveAtSwap(Index);
		}
	}
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Actor = *It;
		const bool bContent = Actor->IsA<ASFItemBase>() || Actor->IsA<ASFDepositV2>() || Actor->IsA<ASFBuildBase>();
		// Un objet attaché est porté par le joueur ou par le chariot de vente.
		if (bContent && !Actor->IsHidden() && !Actor->GetAttachParentActor() && !Actor->ActorHasTag(AlwaysVisibleTag)
			&& ContainsLocation(Actor->GetActorLocation()))
		{
			SetContentHidden(Actor, true);
			HiddenContents.Add(Actor);
		}
	}
}

void ASFMineFloor::ShowContents()
{
	for (const TWeakObjectPtr<AActor>& Actor : HiddenContents)
	{
		if (Actor.IsValid())
		{
			SetContentHidden(Actor.Get(), false);
		}
	}
	HiddenContents.Reset();
}

bool ASFMineFloor::ShouldBeShown() const
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		return true;
	}
	const FVector Location = Player->GetActorLocation();
	if (IsInBox(ViewZone, Location) || IsInBox(ShaftViewZone, Location))
	{
		return true;
	}
	// La vue d'un portail proche ne doit pas montrer un étage vide.
	for (TActorIterator<ASFPortal> It(GetWorld()); It; ++It)
	{
		const ASFPortal* Other = It->LinkedPortal;
		if (Other && ContainsLocation(Other->GetActorLocation())
			&& FVector::DistSquared(Location, It->GetActorLocation()) < FMath::Square(PortalViewDistance))
		{
			return true;
		}
	}
	return false;
}

void ASFMineFloor::SetShown(bool bNewShown)
{
	if (bNewShown == bShown)
	{
		return;
	}
	bShown = bNewShown;
	for (const TWeakObjectPtr<AActor>& Actor : Scenery)
	{
		// Les champignons cassés et les rochers détruits ne sont plus là.
		if (Actor.IsValid())
		{
			Actor->SetActorHiddenInGame(!bShown);
		}
	}
	if (bShown)
	{
		ShowContents();
	}
	else
	{
		HideContents();
	}
	OnShownChanged.Broadcast(bShown);
}
