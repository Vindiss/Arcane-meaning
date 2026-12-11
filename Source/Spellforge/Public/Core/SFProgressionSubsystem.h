// SpellForge - contrat partagé (sf-01-core) : progression. Squelette sf-01, logique fine sf-05. Voir docs/contracts.md.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameplayTagContainer.h"
#include "Core/SFCoreTypes.h"
#include "Core/SFSaveable.h"
#include "SFProgressionSubsystem.generated.h"

class UDataTable;

/**
 * Diffusé quand un article de boutique devient disponible à l'achat.
 * Déclenché par USFProgressionSubsystem::RegisterDelivery (objectif atteint) ou UnlockItem.
 * N'est pas rediffusé au chargement d'une sauvegarde (écouter USFSaveSubsystem::OnAfterLoad puis interroger IsItemUnlocked).
 * Écouté par la boutique (sf-05) et l'UI (sf-08).
 * @param ItemId  Identifiant de l'article débloqué.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSFOnItemUnlockedSignature, FName, ItemId);

/**
 * Diffusé quand le niveau d'une amélioration change.
 * Déclenché par USFProgressionSubsystem::SetUpgradeLevel et par ReadFromSave (pour chaque niveau modifié).
 * Écouté par les systèmes qui appliquent l'amélioration (joueur, foreuses, construction…).
 * @param UpgradeTag  Tag de l'amélioration (Upgrade.*).
 * @param NewLevel    Nouveau niveau (>= 0).
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSFOnUpgradeChangedSignature, FGameplayTag, UpgradeTag, int32, NewLevel);

/**
 * Diffusé quand une livraison fait avancer un objectif de déblocage.
 * Déclenché par USFProgressionSubsystem::RegisterDelivery. Écouté par l'UI de la boutique (sf-05, sf-08).
 * @param ItemId     Article concerné.
 * @param Delivered  Nombre d'unités valides livrées jusqu'ici.
 * @param Required   Nombre d'unités demandées par l'objectif.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FSFOnObjectiveProgressChangedSignature, FName, ItemId, int32, Delivered, int32, Required);

/**
 * Objectifs de livraison, articles débloqués et niveaux d'amélioration.
 * Les objectifs sont lus dans DT_ShopItems (réglages projet > ShopItemsTable) à l'initialisation,
 * ou enregistrés à la main via RegisterObjective.
 */
UCLASS()
class SPELLFORGE_API USFProgressionSubsystem : public UGameInstanceSubsystem, public ISFSaveable
{
	GENERATED_BODY()

public:
	/**
	 * Initialise le subsystem : enregistre les objectifs de la table DT_ShopItems déclarée dans les réglages projet.
	 * @param Collection  Collection de subsystems de la GameInstance.
	 */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/**
	 * Enregistre (ou remplace) l'objectif de déblocage d'un article. Un objectif sans livraison (quantité 0)
	 * débloque l'article immédiatement, sans diffuser OnItemUnlocked.
	 * @param ItemId     Identifiant de l'article.
	 * @param Objective  Objectif de livraison.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Progression")
	void RegisterObjective(FName ItemId, const FSFDeliveryObjective& Objective);

	/**
	 * Enregistre les objectifs de toutes les lignes d'une table FSFShopItemRow.
	 * @param ShopItemsTable  Table à lire (lignes FSFShopItemRow).
	 * @return Nombre d'objectifs enregistrés.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Progression")
	int32 RegisterObjectivesFromTable(const UDataTable* ShopItemsTable);

	/**
	 * Compte une livraison de minerai pour tous les objectifs non atteints qu'elle satisfait
	 * (type correspondant et pureté >= MinPurity), une seule fois par objectif.
	 * Les délégués sont diffusés après la mise à jour de tous les objectifs : OnObjectiveProgressChanged pour chacun,
	 * puis OnItemUnlocked pour chaque objectif atteint. Un écouteur peut donc rappeler cette fonction sans risque.
	 * Appelée par la zone de livraison de la boutique (sf-05).
	 * @param Ore  Minerai livré.
	 * @return Nombre d'objectifs qui ont compté cette livraison.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Progression")
	int32 RegisterDelivery(const FSFOreInstance& Ore);

	/**
	 * Nombre d'unités valides livrées pour l'objectif d'un article.
	 * @param ItemId  Identifiant de l'article.
	 * @return Unités livrées (0 si l'article est inconnu).
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Progression")
	int32 GetObjectiveProgress(FName ItemId) const;

	/**
	 * Lit l'objectif de déblocage d'un article.
	 * @param ItemId        Identifiant de l'article.
	 * @param OutObjective  Objectif trouvé (inchangé sinon).
	 * @return true si un objectif est enregistré pour cet article.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Progression")
	bool GetObjective(FName ItemId, FSFDeliveryObjective& OutObjective) const;

	/**
	 * Indique si un article est disponible à l'achat.
	 * @param ItemId  Identifiant de l'article.
	 * @return true si l'article est débloqué.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Progression")
	bool IsItemUnlocked(FName ItemId) const;

	/**
	 * Débloque un article sans livraison (récompense scénarisée, triche de debug). Diffuse OnItemUnlocked s'il ne l'était pas.
	 * @param ItemId  Identifiant de l'article.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Progression")
	void UnlockItem(FName ItemId);

	/**
	 * Enregistre l'achat d'un exemplaire d'un article (pour le prix progressif, voir USFOreLibrary::ComputeShopItemPrice).
	 * N'encaisse rien et n'accorde pas l'amélioration : la boutique (sf-05) appelle TrySpend et SetUpgradeLevel.
	 * @param ItemId  Identifiant de l'article acheté.
	 * @return Nombre d'exemplaires achetés après cet achat.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Progression")
	int32 RegisterPurchase(FName ItemId);

	/**
	 * Nombre d'exemplaires déjà achetés d'un article.
	 * @param ItemId  Identifiant de l'article.
	 * @return Exemplaires achetés (0 si jamais acheté).
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Progression")
	int32 GetPurchaseCount(FName ItemId) const;

	/**
	 * Niveau actuel d'une amélioration.
	 * @param UpgradeTag  Tag de l'amélioration (Upgrade.*).
	 * @return Niveau (0 si jamais achetée).
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Progression", meta = (Categories = "Upgrade"))
	int32 GetUpgradeLevel(FGameplayTag UpgradeTag) const;

	/**
	 * Fixe le niveau d'une amélioration (clampé à >= 0). Diffuse OnUpgradeChanged si le niveau change.
	 * @param UpgradeTag  Tag de l'amélioration (Upgrade.*).
	 * @param NewLevel    Nouveau niveau.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Progression", meta = (Categories = "Upgrade"))
	void SetUpgradeLevel(FGameplayTag UpgradeTag, int32 NewLevel);

	/**
	 * Écrit progression des objectifs, articles débloqués, achats et améliorations. Appelée par USFSaveSubsystem.
	 * @param SaveGame  Sauvegarde à remplir.
	 */
	virtual void WriteToSave_Implementation(USFSaveGame* SaveGame) override;

	/**
	 * Remplace progression, articles débloqués, achats et améliorations par ceux de la sauvegarde
	 * (une sauvegarde vierge remet tout à zéro). Diffuse OnUpgradeChanged pour chaque niveau modifié.
	 * Appelée par USFSaveSubsystem (chargement, nouvelle partie).
	 * @param SaveGame  Sauvegarde à lire.
	 */
	virtual void ReadFromSave_Implementation(const USFSaveGame* SaveGame) override;

	/** Diffusé quand un article est débloqué (voir FSFOnItemUnlockedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Progression")
	FSFOnItemUnlockedSignature OnItemUnlocked;

	/** Diffusé quand une amélioration change de niveau (voir FSFOnUpgradeChangedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Progression")
	FSFOnUpgradeChangedSignature OnUpgradeChanged;

	/** Diffusé quand une livraison fait avancer un objectif (voir FSFOnObjectiveProgressChangedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Progression")
	FSFOnObjectiveProgressChangedSignature OnObjectiveProgressChanged;

private:
	/** Objectif de déblocage de chaque article. */
	UPROPERTY(Transient)
	TMap<FName, FSFDeliveryObjective> Objectives;

	/** Unités valides livrées par article. */
	UPROPERTY(Transient)
	TMap<FName, int32> ObjectiveProgress;

	/** Articles débloqués. */
	UPROPERTY(Transient)
	TSet<FName> UnlockedItems;

	/** Exemplaires achetés par article. */
	UPROPERTY(Transient)
	TMap<FName, int32> PurchaseCounts;

	/** Niveau de chaque amélioration achetée. */
	UPROPERTY(Transient)
	TMap<FGameplayTag, int32> UpgradeLevels;
};
