// Mémoire de la boutique physique : minerais livrés, emplacements débloqués, potions achetées.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SFShopSubsystem.generated.h"

/** Diffusé quand un emplacement d'exposition vient d'être débloqué (livraison de minerais). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSFOnShopSlotUnlocked, FName, SlotId);

/** Diffusé quand une potion (amélioration à achat unique) vient d'être achetée. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSFOnShopUpgradeBought, FName, UpgradeId);

/** Diffusé quand des minerais sont livrés à la trémie ; donne le total cumulé de ce type. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSFOnShopOreDelivered, FName, OreType, int32, TotalForType);

UCLASS()
class SPELLFORGE_API USFShopSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Un emplacement vient d'être débloqué. */
	UPROPERTY(BlueprintAssignable, Category = "Shop")
	FSFOnShopSlotUnlocked OnSlotUnlocked;

	/** Une potion vient d'être achetée : le jeu applique l'amélioration correspondante. */
	UPROPERTY(BlueprintAssignable, Category = "Shop")
	FSFOnShopUpgradeBought OnUpgradeBought;

	/** Des minerais viennent d'être livrés à la trémie. */
	UPROPERTY(BlueprintAssignable, Category = "Shop")
	FSFOnShopOreDelivered OnOreDelivered;

	/** Ajoute des minerais livrés au total cumulé du type, puis prévient les emplacements. */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void RegisterDelivery(FName OreType, int32 Amount = 1);

	/** Total cumulé de minerais livrés pour ce type. */
	UFUNCTION(BlueprintPure, Category = "Shop")
	int32 GetDelivered(FName OreType) const;

	/** Vrai si l'emplacement a déjà été débloqué. */
	UFUNCTION(BlueprintPure, Category = "Shop")
	bool IsSlotUnlocked(FName SlotId) const;

	/** Mémorise l'emplacement comme débloqué et prévient les écouteurs (signal près du parchemin). */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void MarkSlotUnlocked(FName SlotId, bool bBroadcast);

	/** Vrai si la potion a déjà été achetée (achat unique). */
	UFUNCTION(BlueprintPure, Category = "Shop")
	bool IsUpgradeBought(FName UpgradeId) const;

	/** Mémorise la potion comme achetée et prévient le jeu. */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void MarkUpgradeBought(FName UpgradeId);

private:
	/** Total cumulé de minerais livrés, par type. */
	TMap<FName, int32> Delivered;

	/** Emplacements déjà débloqués. */
	TSet<FName> UnlockedSlots;

	/** Potions déjà achetées. */
	TSet<FName> BoughtUpgrades;
};
