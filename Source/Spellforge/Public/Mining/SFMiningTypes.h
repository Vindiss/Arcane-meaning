// SpellForge - minage (sf-03) : couches, réglages et état de la réserve d'un gisement.

#pragma once

#include "CoreMinimal.h"
#include "SFMiningTypes.generated.h"

/** Façon dont la réserve d'un gisement se recharge. */
UENUM(BlueprintType)
enum class ESFDepositRechargeMode : uint8
{
	/** Aucune recharge unité par unité : une fois vide, le gisement se reforme d'un bloc après un délai. */
	Reformation	UMETA(DisplayName = "Reformation d'un bloc"),
	/** La réserve remonte d'une unité à intervalle régulier (GDD §7.2). */
	Continuous	UMETA(DisplayName = "Recharge continue")
};

/** Couche d'un gisement : un nombre d'unités et la plage de pureté des géodes qu'elles donnent. */
USTRUCT(BlueprintType)
struct SPELLFORGE_API FSFDepositLayer
{
	GENERATED_BODY()

	/** Nombre d'unités (géodes) contenues dans la couche. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining", meta = (ClampMin = "0"))
	int32 Quantity = 0;

	/** Pureté minimale (incluse) des géodes de la couche. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining", meta = (ClampMin = "0", ClampMax = "10"))
	int32 MinPurity = 0;

	/** Pureté maximale (incluse) des géodes de la couche. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining", meta = (ClampMin = "0", ClampMax = "10"))
	int32 MaxPurity = 0;

	/** Couche vide de pureté 0. */
	FSFDepositLayer() = default;

	/**
	 * Construit une couche.
	 * @param InQuantity   Nombre d'unités.
	 * @param InMinPurity  Pureté minimale.
	 * @param InMaxPurity  Pureté maximale.
	 */
	FSFDepositLayer(int32 InQuantity, int32 InMinPurity, int32 InMaxPurity)
		: Quantity(InQuantity), MinPurity(InMinPurity), MaxPurity(InMaxPurity)
	{
	}

	/**
	 * Tire une pureté uniforme dans la plage de la couche (bornes incluses, clampées dans [0, 10]).
	 * @return Pureté tirée.
	 */
	int32 RollPurity() const;
};

/** Réglages de la réserve d'un gisement : couches (minées dans l'ordre) et mode de recharge. */
USTRUCT(BlueprintType)
struct SPELLFORGE_API FSFDepositReserveConfig
{
	GENERATED_BODY()

	/** Couches, de la première minée (indice 0) à la plus profonde. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining")
	TArray<FSFDepositLayer> Layers;

	/** Mode de recharge de la réserve. */
	// TODO-DESIGN : valeur provisoire (reformation d'un bloc par défaut, à confirmer face au GDD §7.2)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining")
	ESFDepositRechargeMode RechargeMode = ESFDepositRechargeMode::Reformation;

	/** Mode « Reformation » : secondes entre l'épuisement et la reformation (0 ou moins : jamais). */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining", meta = (Units = "s"))
	float ReformationDelay = 60.f;

	/** Mode « Recharge continue » : secondes pour regagner une unité (0 ou moins : jamais). */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining", meta = (Units = "s"))
	float RegenInterval = 20.f;

	/**
	 * Nombre total d'unités d'un gisement plein.
	 * @return Somme des quantités positives des couches.
	 */
	int32 GetCapacity() const;
};

/**
 * État de la réserve d'un gisement. Ne stocke que ce qui a été consommé : un état par défaut vaut « gisement plein ».
 * Les réglages sont passés en paramètre, ce qui rend la logique testable sans monde.
 */
USTRUCT(BlueprintType)
struct SPELLFORGE_API FSFDepositReserve
{
	GENERATED_BODY()

	/** Unités consommées par la pioche. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "SpellForge|Mining")
	int32 ConsumedUnits = 0;

	/** Temps écoulé vers la prochaine recharge, en secondes. */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "SpellForge|Mining")
	float RechargeElapsed = 0.f;

	/**
	 * Unités encore disponibles à la pioche.
	 * @param Config  Réglages de la réserve.
	 * @return Unités restantes (>= 0).
	 */
	int32 GetRemaining(const FSFDepositReserveConfig& Config) const;

	/**
	 * Indique si la réserve est vide.
	 * @param Config  Réglages de la réserve.
	 * @return true s'il ne reste aucune unité.
	 */
	bool IsEmpty(const FSFDepositReserveConfig& Config) const;

	/**
	 * Couche dans laquelle sera prise la prochaine unité.
	 * @param Config  Réglages de la réserve.
	 * @return Indice de couche, ou INDEX_NONE si la réserve est vide.
	 */
	int32 GetCurrentLayerIndex(const FSFDepositReserveConfig& Config) const;

	/**
	 * Retire une unité.
	 * @param Config  Réglages de la réserve.
	 * @return true si une unité a été retirée.
	 */
	bool ConsumeUnit(const FSFDepositReserveConfig& Config);

	/**
	 * Indique si le temps qui passe peut encore modifier la réserve.
	 * @param Config  Réglages de la réserve.
	 * @return true si une recharge est en cours.
	 */
	bool IsRecharging(const FSFDepositReserveConfig& Config) const;

	/**
	 * Fait avancer la recharge.
	 * @param Config        Réglages de la réserve.
	 * @param DeltaSeconds  Temps écoulé.
	 * @return true si au moins une unité a été regagnée.
	 */
	bool Advance(const FSFDepositReserveConfig& Config, float DeltaSeconds);
};
