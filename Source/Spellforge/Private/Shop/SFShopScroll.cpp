// SpellForge - boutique (sf-05) : parchemin.

#include "Shop/SFShopScroll.h"

#define LOCTEXT_NAMESPACE "SFShopScroll"

ASFShopScroll::ASFShopScroll()
{
	InteractionText = LOCTEXT("Open", "Ouvrir la boutique");
}

void ASFShopScroll::OpenShop(AActor* Opener)
{
	const bool bFirstTime = !bShopOpened;
	bShopOpened = true;
	OnShopOpened(Opener, bFirstTime);
}

void ASFShopScroll::Interact_Implementation(AActor* InteractingActor)
{
	OpenShop(InteractingActor);
}

FText ASFShopScroll::GetInteractionText_Implementation() const
{
	return InteractionText;
}

bool ASFShopScroll::CanInteract_Implementation(AActor* InteractingActor) const
{
	return true;
}

#undef LOCTEXT_NAMESPACE
