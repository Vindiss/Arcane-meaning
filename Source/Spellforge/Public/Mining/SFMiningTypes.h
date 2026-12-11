// SpellForge - minage (sf-03) : couches d'un gisement.

#pragma once

#include "CoreMinimal.h"
#include "SFMiningTypes.generated.h"

/**
 * Couche d'un gisement, délimitée par les PV restants, avec la plage de pureté des géodes qu'elle donne.
 * Les couches se rangent de la surface (seuil le plus haut) à la plus profonde (seuil 0).
 */
USTRUCT(BlueprintType)
struct SPELLFORGE_API FSFDepositLayer
{
	GENERATED_BODY()

	/** Part des PV restants (0-1) à partir de laquelle la couche est active, borne incluse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining", meta = (ClampMin = "0", ClampMax = "1"))
	float MinHealthRatio = 0.f;

	/** Pureté minimale (incluse) des géodes de la couche. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining", meta = (ClampMin = "0", ClampMax = "10"))
	int32 MinPurity = 0;

	/** Pureté maximale (incluse) des géodes de la couche. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining", meta = (ClampMin = "0", ClampMax = "10"))
	int32 MaxPurity = 0;

	/** Couche de pureté 0, active jusqu'au dernier PV. */
	FSFDepositLayer() = default;

	/**
	 * Construit une couche.
	 * @param InMinHealthRatio  Seuil bas en part de PV restants.
	 * @param InMinPurity       Pureté minimale.
	 * @param InMaxPurity       Pureté maximale.
	 */
	FSFDepositLayer(float InMinHealthRatio, int32 InMinPurity, int32 InMaxPurity)
		: MinHealthRatio(InMinHealthRatio), MinPurity(InMinPurity), MaxPurity(InMaxPurity)
	{
	}

	/**
	 * Tire une pureté uniforme dans la plage de la couche (bornes incluses, clampées dans [0, 10]).
	 * @return Pureté tirée.
	 */
	int32 RollPurity() const;

	/**
	 * Couche active pour une part de PV restants : la première dont le seuil est atteint, sinon la dernière.
	 * @param Layers       Couches, de la surface à la plus profonde.
	 * @param HealthRatio  PV restants entre 0 et 1.
	 * @return Indice de couche, ou INDEX_NONE si la liste est vide.
	 */
	static int32 FindIndexForHealthRatio(const TArray<FSFDepositLayer>& Layers, float HealthRatio);
};
