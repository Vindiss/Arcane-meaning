// Accès aux composants posés dans les Blueprints (ils gardent leurs meshes et réglages).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"

class AActor;

/** Renvoie le composant de l'acteur qui porte ce nom et ce type, ou nullptr. */
template <typename T>
T* SFFindComponent(const AActor* Actor, const TCHAR* Name)
{
	if (!Actor)
	{
		return nullptr;
	}
	TInlineComponentArray<T*> Components(Actor);
	for (T* Component : Components)
	{
		if (Component->GetFName() == FName(Name))
		{
			return Component;
		}
	}
	return nullptr;
}
