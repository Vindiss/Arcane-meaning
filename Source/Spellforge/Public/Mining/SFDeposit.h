// SpellForge - minage (sf-03) : gisement.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Core/SFCoreTypes.h"
#include "Core/SFMineable.h"
#include "Core/SFSaveable.h"
#include "Mining/SFMiningTypes.h"
#include "SFDeposit.generated.h"

class ASFGeode;
class UArrowComponent;
class UStaticMeshComponent;

/**
 * Gisement : des PV (DT_Ores), et une réserve répartie en couches. Quand les PV tombent à 0, une géode sort et les PV
 * remontent au maximum. La pioche consomme une unité de réserve par géode, la foreuse (ASFDrill) n'en consomme pas.
 * Réserve vide : la pioche ne produit plus rien, la foreuse continue (GDD §7.2).
 * La réserve se recharge selon ReserveConfig (reformation d'un bloc ou unité par unité).
 */
UCLASS()
class SPELLFORGE_API ASFDeposit : public AActor, public ISFMineable, public ISFSaveable
{
	GENERATED_BODY()

public:
	/** Crée le mesh du gisement et le point de sortie des géodes, et règle les valeurs par défaut du charbon. */
	ASFDeposit();

	/**
	 * Inflige des dégâts d'extraction. Une seule géode au plus par coup (l'excès de dégâts est perdu).
	 * Appelée par la pioche (sf-02) et les foreuses.
	 * @param Damage       Dégâts du coup.
	 * @param ShinyChance  Probabilité (0-1) que la géode soit brillante.
	 * @param Source       Auteur du coup ; une ASFDrill ne consomme pas la réserve, tout autre auteur la consomme.
	 * @return true si une géode a été générée par ce coup.
	 */
	virtual bool ApplyMiningDamage_Implementation(float Damage, float ShinyChance, AActor* Source) override;

	/**
	 * Enregistre la réserve, la recharge en cours et les dégâts subis. Appelée par USFSaveSubsystem.
	 * @param SaveGame  Sauvegarde à remplir.
	 */
	virtual void WriteToSave_Implementation(USFSaveGame* SaveGame) override;

	/**
	 * Restaure l'état sauvegardé ; sans enregistrement, le gisement redevient plein et intact.
	 * Appelée par USFSaveSubsystem (chargement, nouvelle partie).
	 * @param SaveGame  Sauvegarde à lire.
	 */
	virtual void ReadFromSave_Implementation(const USFSaveGame* SaveGame) override;

	/**
	 * Fait avancer la recharge tant qu'elle est en cours.
	 * @param DeltaSeconds  Temps écoulé.
	 */
	virtual void Tick(float DeltaSeconds) override;

	/**
	 * Fait avancer la recharge de la réserve (utilisée par Tick, et utile en test ou pour une ancre temporelle).
	 * @param DeltaSeconds  Temps écoulé.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Mining")
	void AdvanceRecharge(float DeltaSeconds);

	/**
	 * Unités encore disponibles à la pioche.
	 * @return Unités restantes.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Mining")
	int32 GetRemainingUnits() const { return Reserve.GetRemaining(ReserveConfig); }

	/**
	 * Indique si la réserve est vide.
	 * @return true si la pioche ne peut plus rien extraire.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Mining")
	bool IsDepleted() const { return Reserve.IsEmpty(ReserveConfig); }

	/**
	 * Couche en cours d'extraction.
	 * @return Indice dans ReserveConfig.Layers, ou -1 si la réserve est vide.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Mining")
	int32 GetCurrentLayerIndex() const { return Reserve.GetCurrentLayerIndex(ReserveConfig); }

	/**
	 * PV maximaux, lus dans DT_Ores (DepositHP) ou FallbackMaxHealth si le minerai est absent de la table.
	 * @return PV maximaux (> 0).
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Mining")
	float GetMaxHealth() const;

	/**
	 * PV restants avant la prochaine géode.
	 * @return PV dans ]0, GetMaxHealth()].
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Mining")
	float GetHealth() const;

	/**
	 * Mesh principal du gisement (reçoit les coups de pioche et la détection des foreuses).
	 * @return Composant mesh.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Mining")
	UStaticMeshComponent* GetMesh() const { return Mesh; }

	/** Réglages de la réserve (couches et recharge), modifiables gisement par gisement. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining")
	FSFDepositReserveConfig ReserveConfig;

	/** Minerai du gisement (nom de ligne de DT_Ores). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining", meta = (Categories = "Ore"))
	FGameplayTag OreType;

protected:
	/** Applique les fissures, signale l'état initial aux Blueprints et active la recharge si besoin. */
	virtual void BeginPlay() override;

	/**
	 * Event Blueprint : le gisement vient de recevoir un coup (VFX, sons). Déclenché par ApplyMiningDamage.
	 * @param HealthRatio  PV restants entre 0 et 1 (0 : le coup produit une géode).
	 * @param Source       Auteur du coup.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Mining")
	void OnDepositHit(float HealthRatio, AActor* Source);

	/**
	 * Event Blueprint : une géode vient de sortir (débris, son). Déclenché par ApplyMiningDamage.
	 * @param Geode   Géode créée.
	 * @param Source  Auteur du coup.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Mining")
	void OnGeodeExtracted(ASFGeode* Geode, AActor* Source);

	/**
	 * Event Blueprint : la couche en cours a changé (échange des meshes). Déclenché au BeginPlay, après une extraction,
	 * une recharge ou un chargement. N'est pas déclenché quand la réserve se vide (voir OnDepositDepleted).
	 * @param LayerIndex  Nouvelle couche (indice dans ReserveConfig.Layers).
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Mining")
	void OnDepositLayerChanged(int32 LayerIndex);

	/** Event Blueprint : la réserve est vide. Déclenché après la dernière extraction, ou au BeginPlay / chargement. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Mining")
	void OnDepositDepleted();

	/** Event Blueprint : un gisement vide redevient exploitable. Déclenché par la recharge ou un chargement. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Mining")
	void OnDepositRespawned();

	/** Mesh principal du gisement. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Point et direction de sortie des géodes minées à la pioche. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining")
	TObjectPtr<UArrowComponent> GeodeSpawnPoint;

	/** Classe de géode créée (Blueprint enfant de SFGeode portant les meshes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining")
	TSubclassOf<ASFGeode> GeodeClass;

	/** Vitesse de sortie des géodes minées à la pioche, en cm/s. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining", meta = (ClampMin = "0"))
	float EjectSpeed = 300.f;

	/** PV utilisés si DT_Ores ne fournit pas de DepositHP pour ce minerai. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining", meta = (ClampMin = "1"))
	float FallbackMaxHealth = 100.f;

	/** Paramètre matériau des fissures : 0 intact, 1 presque brisé. Appliqué à tous les meshes de l'acteur. */
	UPROPERTY(EditDefaultsOnly, Category = "SpellForge|Mining|Visuals")
	FName CrackParameterName = TEXT("CrackAmount");

private:
	/**
	 * Crée une géode à un point de sortie et la projette.
	 * @param Ore       Minerai de la géode.
	 * @param Point     Composant dont la position et l'axe avant donnent la sortie.
	 * @param Speed     Vitesse de sortie (cm/s).
	 * @return Géode créée, ou nul si la création a échoué.
	 */
	ASFGeode* SpawnGeode(const FSFOreInstance& Ore, const USceneComponent* Point, float Speed);

	/** Met à jour le paramètre de fissures selon les PV restants. */
	void UpdateCracks();

	/** Active le Tick uniquement quand une recharge est en cours. */
	void UpdateTickEnabled();

	/**
	 * Déclenche les events de couche, d'épuisement et de réapparition après un changement de réserve.
	 * @param PreviousLayerIndex  Couche avant le changement (INDEX_NONE si la réserve était vide).
	 */
	void NotifyReserveChanged(int32 PreviousLayerIndex);

	/** État de la réserve. */
	UPROPERTY(VisibleInstanceOnly, Category = "SpellForge|Mining")
	FSFDepositReserve Reserve;

	/** Dégâts accumulés depuis la dernière géode (0 : gisement intact). */
	float DamageTaken = 0.f;
};
