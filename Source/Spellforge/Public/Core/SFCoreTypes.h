// SpellForge - contrats partagés (sf-01-core) : types de base. Voir docs/contracts.md.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "SFCoreTypes.generated.h"

/** État de l'ascenseur, diffusé par USFEventsSubsystem::OnElevatorStateChanged (émis par sf-04). */
UENUM(BlueprintType)
enum class ESFElevatorState : uint8
{
	/** En bas, à l'arrêt : reçoit les minerais, attend que le joueur actionne le levier. */
	Receiving	UMETA(DisplayName = "Réception"),
	/** Monte vers la surface. */
	GoingUp		UMETA(DisplayName = "Montée"),
	/** En haut : vend tout ce qui est encore dans la cabine. */
	Selling		UMETA(DisplayName = "Vente"),
	/** Redescend automatiquement vers l'étage. */
	GoingDown	UMETA(DisplayName = "Descente")
};

/**
 * Une unité de minerai (1 géode = 1 unité), ou un lingot. Valeur copiée partout : vente, livraison, événements, sauvegarde.
 * La pureté est fixée à la création et doit rester dans [PurityMin, PurityMax] : utiliser USFOreLibrary::MakeOreInstance
 * ou FSFOreInstance::SetPurity pour garantir le clamp.
 */
USTRUCT(BlueprintType)
struct SPELLFORGE_API FSFOreInstance
{
	GENERATED_BODY()

	/** Pureté minimale autorisée (règle de jeu, pas une valeur de tuning). */
	static constexpr int32 PurityMin = 0;
	/** Pureté maximale autorisée (règle de jeu, pas une valeur de tuning). */
	static constexpr int32 PurityMax = 10;

	/** Type de minerai ou d'objet (Ore.Coal, Ore.Iron, Item.Ingot.Iron…). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Ore", meta = (Categories = "Ore,Item"))
	FGameplayTag OreType;

	/** Pureté 0 à 10, fixée à la création selon la couche du gisement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Ore", meta = (ClampMin = "0", ClampMax = "10", UIMin = "0", UIMax = "10"))
	int32 Purity = 0;

	/** Vrai si la géode est brillante (se cumule avec la pureté pour la valeur de vente). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Ore")
	bool bShiny = false;

	/** Température en °C (utile pour les lingots chauds ; 0 pour une géode brute). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Ore")
	float Temperature = 0.f;

	/** Constructeur par défaut : minerai invalide (tag vide), pureté 0, non brillant. */
	FSFOreInstance() = default;

	/**
	 * Construit une instance en clampant la pureté.
	 * @param InOreType      Tag du minerai.
	 * @param InPurity       Pureté souhaitée (clampée dans [0, 10]).
	 * @param bInShiny       Brillance.
	 * @param InTemperature  Température initiale en °C.
	 */
	FSFOreInstance(const FGameplayTag& InOreType, int32 InPurity, bool bInShiny = false, float InTemperature = 0.f)
		: OreType(InOreType), Purity(ClampPurity(InPurity)), bShiny(bInShiny), Temperature(InTemperature)
	{
	}

	/**
	 * Ramène une pureté dans [PurityMin, PurityMax].
	 * @param InPurity  Pureté brute.
	 * @return Pureté clampée.
	 */
	static int32 ClampPurity(int32 InPurity)
	{
		return FMath::Clamp(InPurity, PurityMin, PurityMax);
	}

	/**
	 * Affecte la pureté en la clampant dans [0, 10].
	 * @param InPurity  Pureté souhaitée.
	 */
	void SetPurity(int32 InPurity)
	{
		Purity = ClampPurity(InPurity);
	}

	/**
	 * Pureté garantie dans [0, 10], même si le champ a été modifié sans clamp (ex. depuis un Blueprint).
	 * @return Pureté clampée.
	 */
	int32 GetClampedPurity() const
	{
		return ClampPurity(Purity);
	}

	/**
	 * Indique si l'instance décrit un minerai réel.
	 * @return true si OreType est un tag valide.
	 */
	bool IsValid() const
	{
		return OreType.IsValid();
	}
};

/** Objectif de livraison qui débloque un article de boutique : N minerais d'un type, d'une pureté minimale. */
USTRUCT(BlueprintType)
struct SPELLFORGE_API FSFDeliveryObjective
{
	GENERATED_BODY()

	/** Type de minerai attendu. Un tag parent (ex. « Ore ») accepte tous ses enfants. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Objective", meta = (Categories = "Ore,Item"))
	FGameplayTag OreType;

	/** Nombre d'unités à livrer. 0 ou moins : article débloqué d'office. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Objective", meta = (ClampMin = "0"))
	int32 Quantity = 0;

	/** Pureté minimale (incluse) pour qu'une livraison compte. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Objective", meta = (ClampMin = "0", ClampMax = "10", UIMin = "0", UIMax = "10"))
	int32 MinPurity = 0;

	/**
	 * Indique si l'objectif demande réellement une livraison.
	 * @return true si le tag est valide et la quantité strictement positive.
	 */
	bool RequiresDelivery() const
	{
		return OreType.IsValid() && Quantity > 0;
	}

	/**
	 * Indique si un minerai livré compte pour cet objectif (bon type et pureté suffisante).
	 * @param Ore  Minerai livré.
	 * @return true si la livraison doit être comptée.
	 */
	bool IsSatisfiedBy(const FSFOreInstance& Ore) const
	{
		return OreType.IsValid()
			&& Ore.OreType.MatchesTag(OreType)
			&& Ore.GetClampedPurity() >= MinPurity;
	}
};
