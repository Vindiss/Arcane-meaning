// SpellForge - contrat partagé (sf-01-core) : contenu de la sauvegarde. Voir docs/contracts.md.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "GameplayTagContainer.h"
#include "SFSaveGame.generated.h"

/**
 * Enregistrement générique d'un objet persistant appartenant à un autre agent (construction posée, machine, géode…).
 * Permet de sauvegarder sans que le socle connaisse la classe concernée.
 */
USTRUCT(BlueprintType)
struct SPELLFORGE_API FSFSaveRecord
{
	GENERATED_BODY()

	/** Identifiant stable et unique de l'enregistrement (voir USFSaveGame::MakeActorRecordId). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Save")
	FName RecordId;

	/** Catégorie libre, pour retrouver tous les enregistrements d'un système (ex. « Building », « Ore »). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Save")
	FName Category;

	/** Classe à faire réapparaître au chargement (vide pour un acteur placé dans le niveau). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Save")
	TSoftClassPtr<AActor> ActorClass;

	/** Transform de l'acteur au moment de la sauvegarde. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Save")
	FTransform Transform;

	/** Données binaires (C++) : en général les propriétés « SaveGame » de l'objet, voir USFSaveGame::SerializeSaveGameProperties. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Save")
	TArray<uint8> Payload;

	/** Valeurs nommées sous forme de texte (pratique en Blueprint). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Save")
	TMap<FName, FString> Values;
};

/**
 * Contenu du fichier de sauvegarde (GDD §18.1). Rempli et relu via ISFSaveable par USFSaveSubsystem.
 * Les données du socle ont des champs dédiés ; les autres systèmes utilisent les enregistrements génériques (Records).
 * Les réglages du joueur (souris, FOV, volumes) n'y sont pas : ils relèvent de UGameUserSettings.
 */
UCLASS(BlueprintType)
class SPELLFORGE_API USFSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Version actuelle du format, à incrémenter en cas de changement incompatible. */
	static constexpr int32 CurrentSaveVersion = 1;

	/** Version du format utilisée à l'écriture. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "SpellForge|Save")
	int32 SaveVersion = CurrentSaveVersion;

	/** Date de la dernière écriture (UTC). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "SpellForge|Save")
	FDateTime SavedAtUtc;

	/** Temps de jeu cumulé sur cette partie, en secondes hors pause (USFSaveSubsystem). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "SpellForge|Save")
	float PlayTimeSeconds = 0.f;

	/** Argent possédé (USFEconomySubsystem). */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Save|Economy")
	int64 Money = 0;

	/** Argent total gagné depuis le début (USFEconomySubsystem). */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Save|Economy")
	int64 TotalMoneyEarned = 0;

	/** Unités livrées par article (USFProgressionSubsystem). */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Save|Progression")
	TMap<FName, int32> ObjectiveProgress;

	/** Articles de boutique débloqués (USFProgressionSubsystem). */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Save|Progression")
	TSet<FName> UnlockedItems;

	/** Exemplaires achetés par article de boutique (USFProgressionSubsystem). */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Save|Progression")
	TMap<FName, int32> PurchaseCounts;

	/** Niveau de chaque amélioration (USFProgressionSubsystem). */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, SaveGame, Category = "SpellForge|Save|Progression")
	TMap<FGameplayTag, int32> UpgradeLevels;

	/** Enregistrements génériques des autres systèmes, indexés par RecordId. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, SaveGame, Category = "SpellForge|Save|Records")
	TMap<FName, FSFSaveRecord> Records;

	/**
	 * Ajoute ou remplace un enregistrement générique.
	 * @param Record  Enregistrement ; son RecordId ne doit pas être vide.
	 * @return true si l'enregistrement a été stocké.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	bool SetRecord(const FSFSaveRecord& Record);

	/**
	 * Cherche un enregistrement générique.
	 * @param RecordId   Identifiant cherché.
	 * @param OutRecord  Enregistrement trouvé (inchangé sinon).
	 * @return true si l'enregistrement existe.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	bool FindRecord(FName RecordId, FSFSaveRecord& OutRecord) const;

	/**
	 * Supprime un enregistrement générique (ex. construction détruite).
	 * @param RecordId  Identifiant à supprimer.
	 * @return true si un enregistrement a été supprimé.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	bool RemoveRecord(FName RecordId);

	/**
	 * Liste les enregistrements d'une catégorie (ex. toutes les constructions à faire réapparaître).
	 * @param Category  Catégorie cherchée.
	 * @return Copie des enregistrements de cette catégorie.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	TArray<FSFSaveRecord> GetRecordsInCategory(FName Category) const;

	/**
	 * Supprime tous les enregistrements d'une catégorie (à appeler avant de réécrire une liste complète).
	 * @param Category  Catégorie à vider.
	 * @return Nombre d'enregistrements supprimés.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	int32 RemoveRecordsInCategory(FName Category);

	/**
	 * Construit un identifiant stable pour un acteur : chemin du niveau + nom de l'acteur.
	 * Stable pour un acteur placé dans un niveau ; pour un acteur créé en jeu, préférer un identifiant propre (GUID sauvegardé).
	 * @param Actor  Acteur concerné.
	 * @return Identifiant, ou NAME_None si Actor est nul.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Save")
	static FName MakeActorRecordId(const AActor* Actor);

	/**
	 * Sérialise les propriétés marquées « SaveGame » d'un objet (UPROPERTY(SaveGame)).
	 * @param Object  Objet à sérialiser.
	 * @return Octets à placer dans FSFSaveRecord::Payload (vide si Object est nul).
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	static TArray<uint8> SerializeSaveGameProperties(UObject* Object);

	/**
	 * Restaure les propriétés marquées « SaveGame » d'un objet depuis des octets produits par SerializeSaveGameProperties.
	 * @param Object   Objet à restaurer.
	 * @param Payload  Octets sauvegardés.
	 * @return true si la restauration a eu lieu.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	static bool DeserializeSaveGameProperties(UObject* Object, const TArray<uint8>& Payload);
};
