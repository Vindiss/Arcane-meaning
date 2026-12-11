// SpellForge - minage (sf-03) : foreuse automatique.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "SFDrill.generated.h"

class UArrowComponent;
class UStaticMeshComponent;

/**
 * Foreuse : frappe à intervalle régulier le gisement (ISFMineable) situé sous elle.
 * Elle ne consomme pas la réserve du gisement. Dégâts et chance de brillance suivent les améliorations
 * Upgrade.Drill.Damage et Upgrade.Drill.Shiny.
 */
UCLASS()
class SPELLFORGE_API ASFDrill : public AActor
{
	GENERATED_BODY()

public:
	/** Crée le mesh de la foreuse et le point d'éjection, et règle les valeurs par défaut. */
	ASFDrill();

	/**
	 * Frappe une fois le gisement situé sous la foreuse. Appelée par le minuteur interne.
	 * @return true si une géode a été générée.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Drill")
	bool PerformDrillHit();

	/**
	 * Allume ou éteint la foreuse (ex. aperçu de construction, interrupteur).
	 * @param bNewActive  true pour forer.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Drill")
	void SetDrillActive(bool bNewActive);

	/**
	 * Indique si la foreuse est allumée.
	 * @return true si elle fore.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Drill")
	bool IsDrillActive() const { return bDrillActive; }

	/**
	 * Indique si le dernier coup a touché un gisement (animations, sons).
	 * @return true si la foreuse est en train de miner.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Drill")
	bool IsMining() const { return bMining; }

	/**
	 * Dégâts par seconde pour un niveau d'amélioration.
	 * @param Level  Niveau de Upgrade.Drill.Damage (clampé à la taille du tableau).
	 * @return Dégâts par seconde (0 si le tableau est vide).
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Drill")
	float GetDamagePerSecondForLevel(int32 Level) const;

	/**
	 * Chance de brillance pour un niveau d'amélioration.
	 * @param Level  Niveau de Upgrade.Drill.Shiny (clampé à la taille du tableau).
	 * @return Probabilité 0-1 (0 si le tableau est vide).
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Drill")
	float GetShinyChanceForLevel(int32 Level) const;

	/**
	 * Indique si la pureté suit la couche en cours du gisement.
	 * @return false : pureté de la première couche.
	 */
	bool FollowsDepositLayer() const { return bFollowDepositLayer; }

	/**
	 * Point d'éjection des géodes forées.
	 * @return Composant dont l'axe avant donne la direction.
	 */
	const USceneComponent* GetEjectPoint() const;

	/**
	 * Vitesse d'éjection des géodes forées.
	 * @return Vitesse en cm/s.
	 */
	float GetEjectSpeed() const { return EjectSpeed; }

protected:
	/** Démarre le minuteur de forage si la foreuse est allumée. */
	virtual void BeginPlay() override;

	/**
	 * Event Blueprint : la foreuse commence ou cesse de miner (sons, animation). Déclenché par PerformDrillHit et SetDrillActive.
	 * @param bNowMining  true si un gisement est touché.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Drill")
	void OnDrillMiningChanged(bool bNowMining);

	/** Mesh de la foreuse. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Drill")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Point et direction d'éjection des géodes. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Drill")
	TObjectPtr<UArrowComponent> EjectPoint;

	/** Dégâts par seconde par niveau d'amélioration (indice 0 : sans amélioration). */
	// TODO-DESIGN : valeur provisoire (docs/balancing/propositions-demo.md §2)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Drill")
	TArray<float> DamagePerSecondByLevel;

	/** Chance de brillance (0-1) par niveau d'amélioration (indice 0 : sans amélioration). */
	// TODO-DESIGN : valeur provisoire (docs/balancing/propositions-demo.md §2)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Drill")
	TArray<float> ShinyChanceByLevel;

	/** Secondes entre deux coups ; chaque coup inflige DPS × intervalle. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Drill", meta = (ClampMin = "0.05", Units = "s"))
	float HitInterval = 0.5f;

	/** Distance de détection du gisement sous l'origine de la foreuse, en cm. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Drill", meta = (ClampMin = "0", Units = "cm"))
	float DetectionDistance = 200.f;

	/** Hauteur au-dessus de l'origine d'où part la détection, en cm. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Drill", meta = (ClampMin = "0", Units = "cm"))
	float DetectionStartHeight = 50.f;

	/** Vitesse d'éjection des géodes, en cm/s. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SpellForge|Drill", meta = (ClampMin = "0"))
	float EjectSpeed = 300.f;

	/** Faux : pureté de la première couche. Vrai : pureté de la couche en cours du gisement. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Drill")
	bool bFollowDepositLayer = false;

	/** Foreuse allumée au démarrage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Drill")
	bool bDrillActive = true;

private:
	/**
	 * Cherche l'acteur ISFMineable le plus proche sous la foreuse.
	 * @return Acteur minable, ou nul.
	 */
	AActor* FindMineableBelow() const;

	/**
	 * Niveau actuel d'une amélioration (0 sans GameInstance).
	 * @param UpgradeTag  Tag Upgrade.*.
	 * @return Niveau.
	 */
	int32 GetUpgradeLevel(const struct FGameplayTag& UpgradeTag) const;

	/**
	 * Mémorise l'état de minage et déclenche OnDrillMiningChanged s'il change.
	 * @param bNewMining  Nouvel état.
	 */
	void SetMining(bool bNewMining);

	/** Démarre ou arrête le minuteur selon bDrillActive. */
	void UpdateTimer();

	/**
	 * Handler du minuteur : déclenché toutes les HitInterval secondes tant que la foreuse est allumée.
	 */
	void OnDrillTimer();

	/** Minuteur de forage. */
	FTimerHandle DrillTimer;

	/** Vrai si le dernier coup a touché un gisement. */
	bool bMining = false;
};
