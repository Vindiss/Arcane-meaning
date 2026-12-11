// SpellForge - contrat partagé (sf-01-core) : économie. Squelette sf-01, logique fine sf-04. Voir docs/contracts.md.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Core/SFCoreTypes.h"
#include "Core/SFSaveable.h"
#include "SFEconomySubsystem.generated.h"

class UCurveFloat;
class UDataTable;

/**
 * Diffusé à chaque variation de l'argent du joueur.
 * Déclenché par USFEconomySubsystem::AddMoney, TrySpend (en cas de succès) et ReadFromSave.
 * Écouté par le HUD (sf-08).
 * @param NewMoney  Solde après la variation.
 * @param Delta     Variation (positive pour un gain, négative pour une dépense).
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSFOnMoneyChangedSignature, int64, NewMoney, int64, Delta);

/**
 * Porte-monnaie du joueur et formule de vente. Vit avec la GameInstance (persiste entre les niveaux).
 * Accès C++ : GetGameInstance()->GetSubsystem<USFEconomySubsystem>(). Accès Blueprint : nœud « Get SFEconomySubsystem ».
 */
UCLASS()
class SPELLFORGE_API USFEconomySubsystem : public UGameInstanceSubsystem, public ISFSaveable
{
	GENERATED_BODY()

public:
	/**
	 * Initialise le subsystem : charge la table des minerais et la courbe de pureté déclarées dans les réglages projet.
	 * @param Collection  Collection de subsystems de la GameInstance.
	 */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/**
	 * Solde actuel.
	 * @return Argent possédé.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Economy")
	int64 GetMoney() const { return Money; }

	/**
	 * Total cumulé de l'argent gagné depuis le début de la partie (GDD §18.1).
	 * @return Somme de tous les AddMoney.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Economy")
	int64 GetTotalMoneyEarned() const { return TotalMoneyEarned; }

	/**
	 * Indique si le joueur peut payer un montant.
	 * @param Amount  Montant à tester (>= 0).
	 * @return true si Amount >= 0 et Money >= Amount.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Economy")
	bool CanAfford(int64 Amount) const;

	/**
	 * Ajoute de l'argent (vente, récompense). Diffuse OnMoneyChanged.
	 * Un montant nul ou négatif est ignoré : pour dépenser, utiliser TrySpend.
	 * @param Amount  Montant à créditer (> 0).
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Economy")
	void AddMoney(int64 Amount);

	/**
	 * Tente de dépenser un montant. Diffuse OnMoneyChanged en cas de succès (si Amount > 0).
	 * @param Amount  Montant à débiter (>= 0).
	 * @return true si le paiement a eu lieu ; false (solde inchangé) si le solde est insuffisant ou le montant négatif.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Economy")
	bool TrySpend(int64 Amount);

	/**
	 * Calcule le prix de vente d'une unité de minerai, sans la vendre.
	 * Formule provisoire : BasePrice (DT_Ores) × courbe de pureté × multiplicateur de brillance (réglages projet), arrondi.
	 * @param Ore  Minerai à estimer.
	 * @return Prix de vente (0 si le minerai est inconnu de DT_Ores).
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Economy")
	int64 ComputeSellValue(const FSFOreInstance& Ore) const;

	/**
	 * Remplace la table des minerais et la courbe de pureté lues dans les réglages projet.
	 * Sert aux tests d'automatisation et aux outils de debug ; en jeu, les réglages projet suffisent.
	 * @param OresTable    Table de lignes FSFOreDefinition (nullptr : aucune table, toute valeur vaut 0).
	 * @param PurityCurve  Courbe de pureté (nullptr : facteur 1.0).
	 */
	void SetSellValueSources(UDataTable* OresTable, UCurveFloat* PurityCurve);

	/**
	 * Écrit Money et TotalMoneyEarned dans la sauvegarde. Appelée par USFSaveSubsystem.
	 * @param SaveGame  Sauvegarde à remplir.
	 */
	virtual void WriteToSave_Implementation(USFSaveGame* SaveGame) override;

	/**
	 * Remplace Money et TotalMoneyEarned par ceux de la sauvegarde (une sauvegarde vierge remet à zéro),
	 * puis diffuse OnMoneyChanged si le solde change. Appelée par USFSaveSubsystem (chargement, nouvelle partie).
	 * @param SaveGame  Sauvegarde à lire.
	 */
	virtual void ReadFromSave_Implementation(const USFSaveGame* SaveGame) override;

	/** Diffusé à chaque variation du solde (voir FSFOnMoneyChangedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Economy")
	FSFOnMoneyChangedSignature OnMoneyChanged;

private:
	/**
	 * Modifie le solde et diffuse OnMoneyChanged si la variation est non nulle.
	 * @param NewMoney  Nouveau solde.
	 */
	void SetMoneyInternal(int64 NewMoney);

	/** Argent possédé. */
	int64 Money = 0;

	/** Total cumulé de l'argent gagné. */
	int64 TotalMoneyEarned = 0;

	/** Table des minerais gardée en mémoire (réglages projet > OresTable). */
	UPROPERTY(Transient)
	TObjectPtr<UDataTable> CachedOresTable;

	/** Courbe de pureté gardée en mémoire (réglages projet > PurityMultiplierCurve). */
	UPROPERTY(Transient)
	TObjectPtr<UCurveFloat> CachedPurityCurve;

	/** Vrai si SetSellValueSources a été appelée : les réglages projet ne sont plus consultés. */
	bool bSellValueSourcesOverridden = false;
};
