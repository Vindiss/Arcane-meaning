// SpellForge - plaques de construction (sf-06).

#pragma once

#include "CoreMinimal.h"
#include "Building/SFBuildable.h"
#include "SFPlate.generated.h"

/** Plaque carrée qui bloque les objets et le vent (GDD §12.9 à 12.11). Un Blueprint enfant par taille. */
UCLASS(Blueprintable)
class SPELLFORGE_API ASFPlate : public ASFBuildable
{
	GENERATED_BODY()

public:
	/** Constructeur : la plaque arrête le vent. */
	ASFPlate();

	/**
	 * Met le mesh à l'échelle de la taille choisie (cube de 1 m).
	 * @param Transform  Transform de construction.
	 */
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Côté de la plaque en mètres. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Plate", meta = (ClampMin = "1", ClampMax = "3"))
	int32 SizeInMeters = 1;

	/** Épaisseur de la plaque. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Plate", meta = (ClampMin = "1", Units = "cm"))
	float Thickness = 10.f;

	/** Masse par mètre carré. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Plate", meta = (ClampMin = "0.1"))
	float MassPerSquareMeter = 60.f;

protected:
	/**
	 * Masse proportionnelle à la surface.
	 * @return Masse en kg.
	 */
	virtual float GetDesiredMass() const override;
};
