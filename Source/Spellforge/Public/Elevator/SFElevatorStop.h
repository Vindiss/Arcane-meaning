// SpellForge - ascenseur (sf-04) : point d'arrêt placé dans le niveau.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "SFElevatorStop.generated.h"

class UArrowComponent;
class USFProgressionSubsystem;

/**
 * Point d'arrêt de l'ascenseur : un par étage, plus un à la surface (point de vente).
 * La position de l'acteur est la position que prend l'ascenseur à cet arrêt.
 */
UCLASS()
class SPELLFORGE_API ASFElevatorStop : public AActor
{
	GENERATED_BODY()

public:
	/** Numéro d'étage renvoyé pour la surface. */
	static constexpr int32 SurfaceFloor = INDEX_NONE;

	/** Constructeur : crée la racine et la flèche de repérage dans l'éditeur. */
	ASFElevatorStop();

	/**
	 * Numéro de l'arrêt.
	 * @return SurfaceFloor pour la surface, sinon FloorNumber.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Elevator")
	int32 GetStopFloor() const { return bIsSurface ? SurfaceFloor : FloorNumber; }

	/**
	 * Indique si l'ascenseur a le droit de desservir cet arrêt.
	 * @param Progression  Progression du joueur ; peut être nulle (seuls les arrêts sans tag sont alors débloqués).
	 * @return true pour la surface, un arrêt sans UnlockTag, ou un UnlockTag de niveau 1 ou plus.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Elevator")
	bool IsUnlocked(const USFProgressionSubsystem* Progression) const;

	/** Numéro d'étage (1, 2…) : plus il est grand, plus l'étage est profond. Ignoré pour la surface. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Elevator", meta = (ClampMin = "0", EditCondition = "!bIsSurface"))
	int32 FloorNumber = 1;

	/** Amélioration qui débloque l'étage (ex. Upgrade.Floor.2). Vide : toujours accessible. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Elevator", meta = (Categories = "Upgrade", EditCondition = "!bIsSurface"))
	FGameplayTag UnlockTag;

	/** Vrai pour l'arrêt de la surface, où le contenu est vendu. Un seul par niveau. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Elevator")
	bool bIsSurface = false;

private:
	/** Flèche de repérage, visible uniquement dans l'éditeur. */
	UPROPERTY(VisibleAnywhere, Category = "SpellForge|Elevator")
	TObjectPtr<UArrowComponent> Arrow;
};
