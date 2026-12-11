// SpellForge - interaction avec les objets visés (sf-02).

#include "Player/SFInteractionComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Core/SFInteractable.h"
#include "GameFramework/Pawn.h"
#include "Player/SFGrabComponent.h"
#include "Player/SFPlayerStatics.h"

USFInteractionComponent::USFInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
}

void USFInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateFocus();
}

bool USFInteractionComponent::TraceTarget(FHitResult& OutHit) const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const USFGrabComponent* Grab = Pawn ? Pawn->FindComponentByClass<USFGrabComponent>() : nullptr;
	return SFPlayer::TraceFromView(Pawn, InteractionRange, TraceChannel, Grab ? Grab->GetHeldActor() : nullptr, OutHit);
}

bool USFInteractionComponent::TryInteract()
{
	FHitResult Hit;
	return TraceTarget(Hit) && InteractWithHit(Hit);
}

bool USFInteractionComponent::InteractWithHit(const FHitResult& Hit)
{
	UObject* Target = FindInteractable(Hit);
	if (!Target || !ISFInteractable::Execute_CanInteract(Target, GetOwner()))
	{
		return false;
	}
	ISFInteractable::Execute_Interact(Target, GetOwner());
	return true;
}

UObject* USFInteractionComponent::FindInteractable(const FHitResult& Hit)
{
	AActor* Actor = Hit.GetActor();
	if (IsValid(Actor) && Actor->Implements<USFInteractable>())
	{
		return Actor;
	}
	UPrimitiveComponent* Component = Hit.GetComponent();
	if (IsValid(Component) && Component->Implements<USFInteractable>())
	{
		return Component;
	}
	return nullptr;
}

void USFInteractionComponent::UpdateFocus()
{
	FHitResult Hit;
	UObject* Target = TraceTarget(Hit) ? FindInteractable(Hit) : nullptr;
	const FText Text = Target ? ISFInteractable::Execute_GetInteractionText(Target) : FText::GetEmpty();
	const bool bCanInteract = Target && ISFInteractable::Execute_CanInteract(Target, GetOwner());

	const bool bSame = FocusedTarget.Get() == Target && bHasFocus == (Target != nullptr)
		&& bFocusedCanInteract == bCanInteract && FocusedText.EqualTo(Text);
	if (bSame)
	{
		return;
	}

	FocusedTarget = Target;
	FocusedText = Text;
	bFocusedCanInteract = bCanInteract;
	bHasFocus = Target != nullptr;
	OnFocusChanged.Broadcast(Target, Text, bCanInteract);
}
