#include "SFVoidTrashCan.h"
#include "SFComponentUtils.h"
#include "Components/SceneComponent.h"

/** Event : initialise le trou noir. */
void ASFVoidTrashCan::BeginPlay()
{
	Super::BeginPlay();
	UpdateVoidEffects();
}

/** Event : met à jour le trou noir quand l'état change. */
void ASFVoidTrashCan::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const USceneComponent* Light = SFFindComponent<USceneComponent>(this, TEXT("VoidLight"));
	if (Light && bIsActive != Light->IsVisible())
	{
		UpdateVoidEffects();
	}
}

/** Affiche ou cache le trou noir et sa lumière. */
void ASFVoidTrashCan::UpdateVoidEffects()
{
	if (USceneComponent* Hole = SFFindComponent<USceneComponent>(this, TEXT("BlackHole")))
	{
		Hole->SetVisibility(bIsActive);
	}
	if (USceneComponent* Light = SFFindComponent<USceneComponent>(this, TEXT("VoidLight")))
	{
		Light->SetVisibility(bIsActive);
	}
}
