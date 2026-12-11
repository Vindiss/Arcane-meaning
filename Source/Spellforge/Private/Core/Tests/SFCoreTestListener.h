// SpellForge - écouteur de délégués pour les tests d'automatisation du socle (sf-01-core).

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "SFCoreTestListener.generated.h"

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
	 * @param ItemId     Article concerné.
	 * @param Delivered  Unités livrées.
	 * @param Required   Unités demandées.
	 */
	UFUNCTION()
	void HandleObjectiveProgressChanged(FName ItemId, int32 Delivered, int32 Required);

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
};
