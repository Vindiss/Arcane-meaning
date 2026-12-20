// Mémoire de la boutique physique : minerais livrés, emplacements débloqués, potions achetées.
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SFShopSubsystem.generated.h"

/** Diffusé quand un emplacement d'exposition vient d'être débloqué (livraison de minerais). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSFOnShopSlotUnlocked, FName, SlotId);

/** Diffusé quand une potion (amélioration à achat unique) vient d'être achetée. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSFOnShopUpgradeBought, FName, UpgradeId);

/** Diffusé quand la progression d'un objectif change (livraison comptée) ; donne l'emplacement concerné. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSFOnShopObjectiveProgress, FName, SlotId);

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

	/** La progression d'un objectif vient de changer. */
	UPROPERTY(BlueprintAssignable, Category = "Shop")
	FSFOnShopObjectiveProgress OnObjectiveProgress;

	/** Quantité déjà livrée pour l'exigence (numéro Index) de l'objectif de cet emplacement. */
	UFUNCTION(BlueprintPure, Category = "Shop")
	int32 GetRequirementProgress(FName SlotId, int32 Index) const;

	/** Ajoute des géodes livrées à une exigence (plafonnée à Max), mémorise et prévient les écouteurs ; renvoie le total. */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	int32 AddRequirementProgress(FName SlotId, int32 Index, int32 Amount, int32 Max);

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
	/** Progression des objectifs : pour chaque emplacement, la quantité livrée par exigence. */
	TMap<FName, TArray<int32>> RequirementProgress;

	/** Emplacements déjà débloqués. */
	TSet<FName> UnlockedSlots;

	/** Potions déjà achetées. */
	TSet<FName> BoughtUpgrades;
};
