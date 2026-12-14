// SpellForge - boutique (sf-05) : règles d'achat communes au présentoir et à la zone d'achat.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Core/SFDataTableRows.h"
#include "SFShopLibrary.generated.h"

class USFProgressionSubsystem;

/** Disponibilité d'un article de boutique. */
UENUM(BlueprintType)
enum class ESFShopOfferState : uint8
{
	/** Achetable maintenant. */
	Available			UMETA(DisplayName = "Disponible"),
	/** Objectif de livraison pas encore atteint. */
	Locked				UMETA(DisplayName = "Verrouillé"),
	/** Le niveau précédent de l'amélioration n'est pas encore acheté. */
	NeedsPreviousLevel	UMETA(DisplayName = "Niveau précédent requis"),
	/** Amélioration déjà achetée. */
	SoldOut				UMETA(DisplayName = "Déjà acheté"),
	/** Ligne mal remplie : ni amélioration valide, ni classe d'acteur à livrer. */
	Unavailable			UMETA(DisplayName = "Indisponible")
};

/** Règles de la boutique (sans état). */
UCLASS()
class SPELLFORGE_API USFShopLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Indique si un article peut être acheté. Une amélioration (GrantedUpgradeTag) s'achète une seule fois et
	 * demande le niveau précédent ; les autres articles (ItemClass) sont rachetables.
	 * @param Row          Ligne de DT_ShopItems.
	 * @param ItemId       Identifiant effectif de l'article.
	 * @param Progression  Progression du joueur ; nulle : Unavailable.
	 * @return État de l'offre.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Shop")
	static ESFShopOfferState GetOfferState(const FSFShopItemRow& Row, FName ItemId, const USFProgressionSubsystem* Progression);

	/**
	 * Lit la ligne désignée par un handle de DataTable.
	 * @param Handle     Table et nom de ligne.
	 * @param OutRow     Ligne trouvée (inchangée sinon).
	 * @param OutItemId  Identifiant effectif (inchangé sinon).
	 * @return true si la ligne existe et est une FSFShopItemRow.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Shop")
	static bool GetShopRow(const FDataTableRowHandle& Handle, FSFShopItemRow& OutRow, FName& OutItemId);
};
