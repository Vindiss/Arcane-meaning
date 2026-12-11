// SpellForge - objets d'aide aux tests d'automatisation du socle (sf-01-core).

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GameplayTagContainer.h"
#include "Core/SFCoreTypes.h"
#include "SFCoreTestListener.generated.h"

class USFProgressionSubsystem;

/** Objet transitoire qui s'abonne aux délégués dynamiques des subsystems et mémorise ce qu'il reçoit. Réservé aux tests. */
UCLASS(Transient, NotBlueprintable, HideDropdown)
class USFCoreTestListener : public UObject
{
	GENERATED_BODY()

public:
	/**
	 * Handler de USFEconomySubsystem::OnMoneyChanged : compte les appels et mémorise les derniers paramètres.
	 * @param NewMoney  Solde reçu.
	 * @param Delta     Variation reçue.
	 */
	UFUNCTION()
	void HandleMoneyChanged(int64 NewMoney, int64 Delta);

	/**
	 * Handler de USFProgressionSubsystem::OnItemUnlocked : mémorise les articles reçus.
	 * @param ItemId  Article débloqué.
	 */
	UFUNCTION()
	void HandleItemUnlocked(FName ItemId);

	/**
	 * Handler de USFProgressionSubsystem::OnObjectiveProgressChanged : compte les appels et mémorise les derniers paramètres.
	 * Si ReentrantTarget est renseigné, rappelle RegisterObjective et RegisterDelivery pendant la diffusion (test de réentrance).
	 * @param ItemId     Article concerné.
	 * @param Delivered  Unités livrées.
	 * @param Required   Unités demandées.
	 */
	UFUNCTION()
	void HandleObjectiveProgressChanged(FName ItemId, int32 Delivered, int32 Required);

	/**
	 * Handler de USFProgressionSubsystem::OnUpgradeChanged : mémorise les niveaux reçus.
	 * @param UpgradeTag  Amélioration concernée.
	 * @param NewLevel    Nouveau niveau.
	 */
	UFUNCTION()
	void HandleUpgradeChanged(FGameplayTag UpgradeTag, int32 NewLevel);

	/** Nombre d'appels à HandleMoneyChanged. */
	int32 MoneyChangedCount = 0;
	/** Dernier solde reçu. */
	int64 LastNewMoney = 0;
	/** Dernière variation reçue. */
	int64 LastDelta = 0;

	/** Articles reçus par HandleItemUnlocked, dans l'ordre. */
	TArray<FName> UnlockedItems;

	/** Nombre d'appels à HandleObjectiveProgressChanged. */
	int32 ProgressChangedCount = 0;
	/** Dernières unités livrées reçues. */
	int32 LastDelivered = 0;
	/** Dernières unités demandées reçues. */
	int32 LastRequired = 0;

	/** Derniers niveaux reçus par HandleUpgradeChanged. */
	TMap<FGameplayTag, int32> ReceivedUpgradeLevels;
	/** Nombre d'appels à HandleUpgradeChanged. */
	int32 UpgradeChangedCount = 0;

	/** Subsystem à rappeler pendant la diffusion d'OnObjectiveProgressChanged (nul : pas de réentrance). */
	UPROPERTY(Transient)
	TObjectPtr<USFProgressionSubsystem> ReentrantTarget;
	/** Minerai relivré pendant la diffusion. */
	FSFOreInstance ReentrantOre;
	/** Nombre de rappels réentrants restant à faire. */
	int32 ReentrantCallsLeft = 0;
};

/** Objet de test portant des propriétés marquées SaveGame et une propriété non sauvegardée. */
UCLASS(Transient, NotBlueprintable, HideDropdown)
class USFCoreTestSaveable : public UObject
{
	GENERATED_BODY()

public:
	/** Entier sauvegardé. */
	UPROPERTY(SaveGame)
	int32 SavedInt = 0;

	/** Texte sauvegardé. */
	UPROPERTY(SaveGame)
	FString SavedString;

	/** Tag sauvegardé. */
	UPROPERTY(SaveGame)
	FGameplayTag SavedTag;

	/** Entier NON sauvegardé (pas de spécificateur SaveGame). */
	UPROPERTY()
	int32 NotSaved = 0;
};
