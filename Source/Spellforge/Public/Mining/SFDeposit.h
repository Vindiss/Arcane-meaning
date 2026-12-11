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
 * Gisement : des PV maximaux (DT_Ores) que la pioche et les foreuses entament sur le même compteur.
 * Une géode sort tous les HPPerGeode PV perdus ; l'excès de dégâts compte pour la suivante.
 * La pureté vient de la couche, définie par les PV restants. À 0 PV le gisement est épuisé, puis se reforme en entier.
 */
UCLASS()
class SPELLFORGE_API ASFDeposit : public AActor, public ISFMineable, public ISFSaveable
{
	GENERATED_BODY()

public:
	/** Crée le mesh du gisement et le point de sortie des géodes, et règle les valeurs par défaut du charbon. */
	ASFDeposit();

	/**
	 * Inflige des dégâts d'extraction. Un gros coup peut lâcher plusieurs géodes. Sans effet sur un gisement épuisé.
	 * Appelée par la pioche (sf-02) et les foreuses.
	 * @param Damage       Dégâts du coup.
	 * @param ShinyChance  Probabilité (0-1) que chaque géode lâchée par ce coup soit brillante.
	 * @param Source       Auteur du coup ; les géodes d'une ASFDrill sortent de son point d'éjection, sinon du gisement.
	 * @return true si au moins une géode a été générée par ce coup.
	 */
	virtual bool ApplyMiningDamage_Implementation(float Damage, float ShinyChance, AActor* Source) override;

	/**
	 * Enregistre les dégâts subis, l'épuisement et le minuteur de reformation. Appelée par USFSaveSubsystem.
	 * @param SaveGame  Sauvegarde à remplir.
	 */
	virtual void WriteToSave_Implementation(USFSaveGame* SaveGame) override;

	/**
	 * Restaure l'état sauvegardé ; sans enregistrement, le gisement redevient intact.
	 * Appelée par USFSaveSubsystem (chargement, nouvelle partie).
	 * @param SaveGame  Sauvegarde à lire.
	 */
	virtual void ReadFromSave_Implementation(const USFSaveGame* SaveGame) override;

	/**
	 * Fait avancer le minuteur de reformation tant que le gisement est épuisé.
	 * @param DeltaSeconds  Temps écoulé.
	 */
	virtual void Tick(float DeltaSeconds) override;

	/**
	 * Fait avancer le minuteur de reformation (utilisée par Tick, et utile en test ou pour une ancre temporelle).
	 * @param DeltaSeconds  Temps écoulé.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Mining")
	void AdvanceReformation(float DeltaSeconds);

	/**
	 * Indique si le gisement est épuisé.
	 * @return true s'il ne prend plus de dégâts en attendant sa reformation.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Mining")
	bool IsDepleted() const { return bDepleted; }

	/**
	 * Couche en cours, d'après les PV restants.
	 * @return Indice dans DepositLayers, ou -1 si le gisement est épuisé ou sans couche.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Mining")
	int32 GetCurrentLayerIndex() const;

	/**
	 * PV maximaux, lus dans DT_Ores (DepositHP) ou FallbackMaxHealth si le minerai est absent de la table.
	 * @return PV maximaux (> 0).
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Mining")
	float GetMaxHealth() const;

	/**
	 * PV restants du gisement.
	 * @return PV dans [0, GetMaxHealth()] ; 0 si épuisé.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Mining")
	float GetHealth() const;

	/**
	 * Mesh principal du gisement (reçoit les coups de pioche et la détection des foreuses).
	 * @return Composant mesh.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Mining")
	UStaticMeshComponent* GetMesh() const { return Mesh; }

	/** Minerai du gisement (nom de ligne de DT_Ores). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining", meta = (Categories = "Ore"))
	FGameplayTag OreType;

	/** PV à perdre pour lâcher une géode. */
	// TODO-DESIGN : valeur provisoire (coût d'une géode de charbon, GDD §7.3)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining", meta = (ClampMin = "1"))
	float HPPerGeode = 100.f;

	/** Couches, de la surface (seuil de PV le plus haut) à la plus profonde. */
	// TODO-DESIGN : valeur provisoire (seuils et puretés)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining")
	TArray<FSFDepositLayer> DepositLayers;

	/** Secondes entre l'épuisement et la reformation (0 ou moins : jamais). */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining", meta = (Units = "s"))
	float ReformationDelay = 60.f;

protected:
	/** Applique les fissures, signale l'état initial aux Blueprints et active le minuteur de reformation si besoin. */
	virtual void BeginPlay() override;

	/**
	 * Event Blueprint : le gisement vient de recevoir un coup (VFX, sons). Déclenché par ApplyMiningDamage.
	 * @param HealthRatio  PV restants du gisement entre 0 et 1.
	 * @param Source       Auteur du coup.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Mining")
	void OnDepositHit(float HealthRatio, AActor* Source);

	/**
	 * Event Blueprint : une géode vient de sortir (débris, son). Déclenché par ApplyMiningDamage, une fois par géode.
	 * @param Geode   Géode créée.
	 * @param Source  Auteur du coup.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Mining")
	void OnGeodeExtracted(ASFGeode* Geode, AActor* Source);

	/**
	 * Event Blueprint : la couche en cours a changé (échange des meshes). Déclenché au BeginPlay, après un coup,
	 * une reformation ou un chargement. N'est pas déclenché à l'épuisement (voir OnDepositDepleted).
	 * @param LayerIndex  Nouvelle couche (indice dans DepositLayers).
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Mining")
	void OnDepositLayerChanged(int32 LayerIndex);

	/** Event Blueprint : les PV sont à 0. Déclenché par le coup qui épuise le gisement, ou au BeginPlay / chargement. */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Mining")
	void OnDepositDepleted();

	/** Event Blueprint : un gisement épuisé est reformé. Déclenché par le minuteur de reformation ou un chargement. */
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

	/** PV maximaux utilisés si DT_Ores ne fournit pas de DepositHP pour ce minerai. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Mining", meta = (ClampMin = "1"))
	float FallbackMaxHealth = 1500.f;

	/** Paramètre matériau des fissures : 0 intact, 1 épuisé. Appliqué à tous les meshes de l'acteur. */
	UPROPERTY(EditDefaultsOnly, Category = "SpellForge|Mining|Visuals")
	FName CrackParameterName = TEXT("CrackAmount");

private:
	/**
	 * Crée une géode à un point de sortie et la projette.
	 * @param Ore    Minerai de la géode.
	 * @param Point  Composant dont la position et l'axe avant donnent la sortie.
	 * @param Speed  Vitesse de sortie (cm/s).
	 * @return Géode créée, ou nul si la création a échoué.
	 */
	ASFGeode* SpawnGeode(const FSFOreInstance& Ore, const USceneComponent* Point, float Speed);

	/** Met à jour le paramètre de fissures selon les PV restants. */
	void UpdateCracks();

	/** Active le Tick uniquement quand une reformation est attendue. */
	void UpdateTickEnabled();

	/**
	 * Déclenche les events de couche, d'épuisement et de reformation après un changement des PV.
	 * @param PreviousLayerIndex  Couche avant le changement.
	 * @param bWasDepleted        Épuisement avant le changement.
	 */
	void NotifyHealthChanged(int32 PreviousLayerIndex, bool bWasDepleted);

	/** Dégâts cumulés depuis la dernière reformation (0 : gisement intact). */
	UPROPERTY(VisibleInstanceOnly, Category = "SpellForge|Mining")
	float DamageTaken = 0.f;

	/** Vrai entre l'épuisement et la reformation. */
	UPROPERTY(VisibleInstanceOnly, Category = "SpellForge|Mining")
	bool bDepleted = false;

	/** Temps écoulé depuis l'épuisement, en secondes. */
	UPROPERTY(VisibleInstanceOnly, Category = "SpellForge|Mining")
	float ReformationElapsed = 0.f;
};
