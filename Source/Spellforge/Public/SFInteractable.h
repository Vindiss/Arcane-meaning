// Interface des objets avec lesquels le joueur interagit (remplace BPI_Interact).
#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "SFInteractable.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USFInteractable : public UInterface
{
	GENERATED_BODY()
};

class ISFInteractable
{
	GENERATED_BODY()

public:
	/** Event : l'objet est lancé par le joueur avec la force donnée. */
	virtual void ThrowObject(float ThrowForce) {}

	/** Event : allume ou éteint l'objet (touche d'activation). */
	virtual void ToggleOnOff() {}

	/** Event : fige ou défige l'objet en place (clic gauche). */
	virtual void ToggleFreeze() {}

	/** Event : action principale de l'outil (clic gauche). */
	virtual void UseToolPrimary() {}

	/** Event : action secondaire de l'outil (clic droit). */
	virtual void UseToolSecondary() {}
};
