// SpellForge - boutique (sf-05) : zone d'achat.

#pragma once

#include "CoreMinimal.h"
#include "Shop/SFShopZone.h"
#include "SFPurchaseZone.generated.h"

class ASFShopItem;
class UArrowComponent;
class USFEconomySubsystem;
class USFProgressionSubsystem;

/** Résultat d'une tentative d'achat. */
UENUM(BlueprintType)
enum class ESFPurchaseResult : uint8
{
	/** Payé. */
	Success			UMETA(DisplayName = "Acheté"),
	/** Solde insuffisant. */
	NotEnoughMoney	UMETA(DisplayName = "Pas assez d'argent"),
	/** Article invalide, verrouillé, déjà acheté ou mal configuré. */
	Unavailable		UMETA(DisplayName = "Indisponible")
};

/** Un article lâché dans cette zone est payé, puis appliqué (amélioration) ou livré (ItemClass). */
UCLASS()
class SPELLFORGE_API ASFPurchaseZone : public ASFShopZone
{
	GENERATED_BODY()

public:
	/** Crée le point de livraison. */
	ASFPurchaseZone();

	/**
	 * Fixe les subsystems utilisés (tests). En jeu, ils viennent de la GameInstance.
	 * @param InEconomy      Porte-monnaie.
	 * @param InProgression  Progression.
	 */
	void SetSubsystems(USFEconomySubsystem* InEconomy, USFProgressionSubsystem* InProgression);

	/** Tente l'achat de chaque article lâché, une seule fois tant qu'il n'est pas repris ou sorti. */
	virtual void ProcessZone() override;

	/**
	 * Achète un article : TrySpend, RegisterPurchase, SetUpgradeLevel, apparition de ItemClass, destruction de l'article.
	 * En cas de refus, rien n'est débité et l'article reste.
	 * @param Item  Article présenté.
	 * @return Résultat.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Shop")
	ESFPurchaseResult TryPurchase(ASFShopItem* Item);

	/** Durée (s) d'affichage d'un message avant le retour au texte normal. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Shop", meta = (ClampMin = "0"))
	float MessageDuration = 3.f;

protected:
	/** Récupère les subsystems et affiche le panneau. */
	virtual void BeginPlay() override;

	/**
	 * Event Blueprint : achat réussi (son, effet). Déclenché par TryPurchase.
	 * @param ItemId          Article acheté.
	 * @param Price           Montant débité.
	 * @param DeliveredActor  Acteur livré, nul pour une amélioration.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Shop")
	void OnPurchaseSucceeded(FName ItemId, int64 Price, AActor* DeliveredActor);

	/**
	 * Event Blueprint : achat refusé (son d'erreur). Déclenché par TryPurchase.
	 * @param Result  Raison du refus.
	 * @param Price   Prix demandé (0 si l'article est indisponible).
	 * @param Money   Solde actuel.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Shop")
	void OnPurchaseRefused(ESFPurchaseResult Result, int64 Price, int64 Money);

	/** Point où apparaît l'acteur acheté. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Shop")
	TObjectPtr<UArrowComponent> DeliveryPoint;

private:
	/**
	 * Affiche un message sur le panneau pendant MessageDuration.
	 * @param Message  Texte.
	 * @param Color    Couleur.
	 */
	void ShowMessage(const FText& Message, const FColor& Color);

	/** Remet le texte normal du panneau (minuteur de ShowMessage). */
	void ResetLabel();

	/** Porte-monnaie du joueur. */
	UPROPERTY(Transient)
	TObjectPtr<USFEconomySubsystem> Economy;

	/** Progression du joueur. */
	UPROPERTY(Transient)
	TObjectPtr<USFProgressionSubsystem> Progression;

	/** Articles déjà traités, encore dans la zone. */
	TSet<TWeakObjectPtr<ASFShopItem>> AttemptedItems;

	/** Minuteur du message. */
	FTimerHandle MessageTimer;
};
