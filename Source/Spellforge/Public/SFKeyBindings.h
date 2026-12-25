// Commandes dont le joueur peut changer la touche (écran Options).
#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

/** Identifiants des commandes réaffectables. */
namespace SFKey
{
	const FName Forward(TEXT("Forward"));
	const FName Back(TEXT("Back"));
	const FName Left(TEXT("Left"));
	const FName Right(TEXT("Right"));
	const FName Jump(TEXT("Jump"));
	const FName Sprint(TEXT("Sprint"));
	const FName Use(TEXT("Use"));
	const FName Grab(TEXT("Grab"));
	const FName Interact(TEXT("Interact"));
	const FName Drop(TEXT("Drop"));
	const FName Activate(TEXT("Activate"));
	const FName Precision(TEXT("Precision"));
	const FName Rotate(TEXT("Rotate"));
	const FName Distance(TEXT("Distance"));
	const FName Pause(TEXT("Pause"));
}

/** Description d'une commande réaffectable. */
struct FSFKeyCommand
{
	/** Identifiant (enregistré dans la sauvegarde). */
	FName Id;

	/** Nom affiché dans les options. */
	FText Label;

	/** Touche d'origine : c'est aussi elle qui est cherchée dans l'Input Mapping Context. */
	FKey DefaultKey;

	/** Vrai pour les déplacements (colonne de gauche). */
	bool bMovement;
};
