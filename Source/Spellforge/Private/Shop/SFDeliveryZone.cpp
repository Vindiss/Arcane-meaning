// SpellForge - boutique (sf-05) : zone de livraison.

#include "Shop/SFDeliveryZone.h"
#include "Components/TextRenderComponent.h"
#include "Core/SFGrabbable.h"
#include "Core/SFProgressionSubsystem.h"
#include "Core/SFSellable.h"
#include "Engine/GameInstance.h"

const FName ASFDeliveryZone::CountedTag(TEXT("SF.Delivered"));

ASFDeliveryZone::ASFDeliveryZone()
{
	Label->SetText(NSLOCTEXT("SFDeliveryZone", "Idle", "Zone de livraison"));
}

void ASFDeliveryZone::SetProgression(USFProgressionSubsystem* InProgression)
{
	Progression = InProgression;
}

void ASFDeliveryZone::BeginPlay()
{
	Super::BeginPlay();

	if (!Progression)
	{
		const UGameInstance* GameInstance = GetGameInstance();
		Progression = GameInstance ? GameInstance->GetSubsystem<USFProgressionSubsystem>() : nullptr;
	}
}

void ASFDeliveryZone::ProcessZone()
{
	for (AActor* Actor : FindActorsInZone())
	{
		TryDeliver(Actor);
	}
}

bool ASFDeliveryZone::TryDeliver(AActor* Actor)
{
	if (!Progression || !IsValid(Actor) || Actor->Tags.Contains(CountedTag) || !Actor->Implements<USFSellable>())
	{
		return false;
	}

	// Un minerai tenu n'est pas « déposé » : CanBeGrabbed est faux tant que quelqu'un le porte.
	if (Actor->Implements<USFGrabbable>() && !ISFGrabbable::Execute_CanBeGrabbed(Actor))
	{
		return false;
	}

	const FSFOreInstance Ore = ISFSellable::Execute_GetOreInstance(Actor);

	// Marqué avant la diffusion des délégués : un écouteur ne peut pas le faire compter deux fois.
	Actor->Tags.Add(CountedTag);
	if (Progression->RegisterDelivery(Ore) == 0)
	{
		Actor->Tags.Remove(CountedTag);
		return false;
	}

	OnOreDelivered(Actor, Ore);
	return true;
}
