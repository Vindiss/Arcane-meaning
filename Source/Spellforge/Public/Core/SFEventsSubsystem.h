// SpellForge - contrat partagé (sf-01-core) : bus d'événements de jeu. Voir docs/contracts.md.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/SFCoreTypes.h"
#include "SFEventsSubsystem.generated.h"

/**
 * Diffusé quand une géode est extraite d'un gisement.
 * Déclenché par BroadcastOreMined, appelée par les gisements (sf-03). Écouté par l'UI (sf-08) et la QA (sf-09).
 * @param Ore      Minerai généré.
 * @param Deposit  Gisement d'origine.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSFOnOreMinedSignature, const FSFOreInstance&, Ore, AActor*, Deposit);

/**
 * Diffusé pour chaque unité vendue.
 * Déclenché par BroadcastOreSold, appelée par l'ascenseur (sf-04) lors de la vente. Écouté par l'UI (sf-08) et la QA (sf-09).
 * @param Ore    Minerai vendu.
 * @param Value  Argent obtenu pour cette unité.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSFOnOreSoldSignature, const FSFOreInstance&, Ore, int64, Value);

/**
 * Diffusé à chaque changement d'état de l'ascenseur.
 * Déclenché par BroadcastElevatorStateChanged, appelée par l'ascenseur (sf-04). Écouté par l'UI (sf-08), les leviers, la QA (sf-09).
 * @param NewState  Nouvel état.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSFOnElevatorStateChangedSignature, ESFElevatorState, NewState);

/**
 * Bus d'événements de jeu : les émetteurs appellent Broadcast…, les écouteurs s'abonnent aux délégués.
 * Évite toute dépendance directe entre systèmes. Ne contient aucune logique de jeu.
 */
UCLASS()
class SPELLFORGE_API USFEventsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Signale l'extraction d'une géode et diffuse OnOreMined.
	 * @param Ore      Minerai généré.
	 * @param Deposit  Gisement d'origine.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Events")
	void BroadcastOreMined(const FSFOreInstance& Ore, AActor* Deposit);

	/**
	 * Signale la vente d'une unité et diffuse OnOreSold. Ne crédite pas l'argent (voir USFEconomySubsystem::AddMoney).
	 * @param Ore    Minerai vendu.
	 * @param Value  Argent obtenu.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Events")
	void BroadcastOreSold(const FSFOreInstance& Ore, int64 Value);

	/**
	 * Mémorise et diffuse le nouvel état de l'ascenseur (OnElevatorStateChanged), même s'il est identique au précédent.
	 * @param NewState  Nouvel état.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Events")
	void BroadcastElevatorStateChanged(ESFElevatorState NewState);

	/**
	 * Dernier état d'ascenseur diffusé (utile pour un écouteur qui s'abonne en cours de partie).
	 * @return Dernier état ; Receiving si aucun n'a encore été diffusé.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Events")
	ESFElevatorState GetLastElevatorState() const { return LastElevatorState; }

	/** Diffusé à chaque géode extraite (voir FSFOnOreMinedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Events")
	FSFOnOreMinedSignature OnOreMined;

	/** Diffusé à chaque unité vendue (voir FSFOnOreSoldSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Events")
	FSFOnOreSoldSignature OnOreSold;

	/** Diffusé à chaque changement d'état de l'ascenseur (voir FSFOnElevatorStateChangedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Events")
	FSFOnElevatorStateChangedSignature OnElevatorStateChanged;

private:
	/** Dernier état d'ascenseur diffusé. */
	ESFElevatorState LastElevatorState = ESFElevatorState::Receiving;
};
