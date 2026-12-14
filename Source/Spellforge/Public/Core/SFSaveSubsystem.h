// SpellForge - contrat partagé (sf-01-core) : sauvegarde (GDD §18.1). Voir docs/contracts.md.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
#include "SFSaveSubsystem.generated.h"

class USFSaveGame;
class UWorld;
struct FActorsInitializedParams;

/**
 * Événement de sauvegarde.
 * OnBeforeSave : déclenché par USFSaveSubsystem::SaveGame juste avant la collecte ISFSaveable.
 * OnAfterLoad  : déclenché par USFSaveSubsystem après application d'une sauvegarde aux subsystems (LoadGame ou premier monde de jeu).
 * @param SaveGame  Sauvegarde concernée.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSFOnSaveGameEventSignature, USFSaveGame*, SaveGame);

/**
 * Fin d'écriture sur disque. Déclenché par USFSaveSubsystem::SaveGame (manuelle, automatique ou à la fermeture).
 * Écouté par l'UI (icône de sauvegarde, sf-08).
 * @param SaveGame  Sauvegarde écrite.
 * @param bSuccess  true si le fichier a bien été écrit.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSFOnSaveCompletedSignature, USFSaveGame*, SaveGame, bool, bSuccess);

/** Résumé d'un emplacement de sauvegarde, pour l'écran de choix. */
USTRUCT(BlueprintType)
struct SPELLFORGE_API FSFSaveSlotInfo
{
	GENERATED_BODY()

	/** Numéro de l'emplacement, à partir de 0. */
	UPROPERTY(BlueprintReadOnly, Category = "SpellForge|Save")
	int32 SlotIndex = 0;

	/** Un fichier existe dans cet emplacement. */
	UPROPERTY(BlueprintReadOnly, Category = "SpellForge|Save")
	bool bExists = false;

	/** Le fichier a pu être lu (faux : illisible ou d'une version plus récente). */
	UPROPERTY(BlueprintReadOnly, Category = "SpellForge|Save")
	bool bReadable = false;

	/** Argent possédé. */
	UPROPERTY(BlueprintReadOnly, Category = "SpellForge|Save")
	int64 Money = 0;

	/** Argent total gagné. */
	UPROPERTY(BlueprintReadOnly, Category = "SpellForge|Save")
	int64 TotalMoneyEarned = 0;

	/** Temps de jeu en secondes. */
	UPROPERTY(BlueprintReadOnly, Category = "SpellForge|Save")
	float PlayTimeSeconds = 0.f;

	/** Date de la dernière écriture (UTC). */
	UPROPERTY(BlueprintReadOnly, Category = "SpellForge|Save")
	FDateTime SavedAtUtc;
};

/**
 * Sauvegarde de la partie (GDD §18.1) : automatique toutes les 15 min de jeu non pausé (réglable) et à la fermeture.
 *
 * Collecte via ISFSaveable :
 *  - les UGameInstanceSubsystem qui implémentent l'interface (économie, progression, subsystems des autres agents) ;
 *  - les acteurs du monde de jeu courant qui l'implémentent ;
 *  - les objets enregistrés via RegisterSaveable.
 *
 * Restauration : le fichier est lu à l'initialisation, puis appliqué aux subsystems et objets enregistrés à l'initialisation
 * des acteurs du premier monde de jeu ; à chaque monde de jeu, les acteurs ISFSaveable reçoivent ReadFromSave
 * avant leur BeginPlay. Les acteurs créés plus tard appellent RestoreObject.
 *
 * Destruction d'un monde : les acteurs et objets inscrits sont collectés au début de la destruction (avant EndPlay),
 * puis ne sont plus jamais recollectés depuis ce monde, pour ne pas écraser leur état par celui d'après EndPlay.
 *
 * Fichier illisible ou d'une version plus récente : il est copié dans un slot de secours avant toute écriture.
 * Si la copie échoue, toute écriture est bloquée pour la session (voir IsSaveWriteBlocked).
 *
 * Emplacements : une seule partie est active à la fois. Toutes les fonctions sans numéro portent sur l'emplacement actif.
 * Le menu principal le ferme (CloseActiveSlot) : rien n'est écrit tant qu'aucune partie n'est rouverte.
 */
UCLASS()
class SPELLFORGE_API USFSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/**
	 * Initialise la sauvegarde : lit le fichier (sans l'appliquer), branche la sauvegarde auto et les événements de monde.
	 * @param Collection  Collection de subsystems de la GameInstance.
	 */
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Fermeture de la GameInstance (quitter le jeu, fin de PIE) : sauvegarde finale si activée, puis débranche tout. */
	virtual void Deinitialize() override;

	/**
	 * Collecte l'état de tous les objets ISFSaveable et l'écrit sur disque. Diffuse OnBeforeSave puis OnSaveCompleted.
	 * Les acteurs d'un monde en cours de destruction ne sont pas recollectés (leur état a été copié avant EndPlay).
	 * @return true si l'écriture a réussi ; false aussi si l'écriture est bloquée (IsSaveWriteBlocked).
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	bool SaveGame();

	/**
	 * Relit le fichier et l'applique aux subsystems, objets enregistrés et acteurs du monde courant. Diffuse OnAfterLoad.
	 * @return true si un fichier existait et a été lu ; false si aucune sauvegarde (une sauvegarde vide est alors créée en mémoire).
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	bool LoadGame();

	/**
	 * Indique si un fichier de sauvegarde existe pour le slot configuré.
	 * @return true si le slot existe.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Save")
	bool HasSaveGame() const;

	/**
	 * Nouvelle partie : supprime le fichier, repart d'une sauvegarde vierge et l'applique (ReadFromSave) aux subsystems,
	 * objets inscrits et acteurs du monde courant, qui reviennent ainsi à leur état initial. Diffuse OnAfterLoad.
	 * Lève le blocage d'écriture éventuel. La sauvegarde suivante écrit l'état remis à zéro.
	 * @return true si aucun fichier ne subsiste (supprimé, ou absent dès le départ).
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	bool DeleteSaveGame();

	/** @return Nombre d'emplacements de sauvegarde (USFCoreSettings::SaveSlotCount). */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Save")
	int32 GetSlotCount() const;

	/**
	 * Nom du fichier d'un emplacement. Le premier garde le nom historique, donc l'ancienne sauvegarde.
	 * @param SlotIndex  Numéro à partir de 0.
	 * @return Nom du slot Unreal.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Save")
	FString GetSlotName(int32 SlotIndex) const;

	/**
	 * Lit le résumé d'un emplacement sans le charger.
	 * @param SlotIndex  Numéro à partir de 0.
	 * @return Résumé (bExists faux si l'emplacement est libre ou le numéro invalide).
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	FSFSaveSlotInfo GetSlotInfo(int32 SlotIndex) const;

	/** @return true si au moins un emplacement contient une sauvegarde. */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Save")
	bool HasAnySaveGame() const;

	/**
	 * Rend un emplacement actif et le charge (partie neuve s'il est libre). La partie précédente n'est pas écrite ici.
	 * @param SlotIndex  Numéro à partir de 0.
	 * @return false si le numéro est invalide.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	bool OpenSlot(int32 SlotIndex);

	/**
	 * Nouvelle partie dans le premier emplacement libre. Les sauvegardes existantes ne sont pas touchées.
	 * @return false si tous les emplacements sont occupés.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	bool StartNewGame();

	/**
	 * Efface définitivement la sauvegarde d'un emplacement.
	 * @param SlotIndex  Numéro à partir de 0.
	 * @return true si aucun fichier ne subsiste.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	bool DeleteSlot(int32 SlotIndex);

	/** Ferme la partie active (menu principal) : plus de sauvegarde ni de temps de jeu jusqu'à OpenSlot. */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	void CloseActiveSlot() { bSlotOpen = false; }

	/** @return Numéro de l'emplacement actif. */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Save")
	int32 GetActiveSlotIndex() const { return ActiveSlotIndex; }

	/** @return true si une partie est ouverte et peut être écrite. */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Save")
	bool IsSlotOpen() const { return bSlotOpen; }

	/**
	 * Sauvegarde en mémoire (dernière lue ou écrite).
	 * @return Sauvegarde courante (jamais nulle après Initialize).
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Save")
	USFSaveGame* GetCurrentSave() const { return CurrentSave; }

	/**
	 * Inscrit un objet ISFSaveable qui n'est ni un subsystem de GameInstance ni un acteur du monde (ex. composant, objet de données).
	 * S'il est inscrit après le chargement, il reçoit immédiatement ReadFromSave.
	 * @param Saveable  Objet implémentant ISFSaveable.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	void RegisterSaveable(UObject* Saveable);

	/**
	 * Désinscrit un objet inscrit via RegisterSaveable.
	 * @param Saveable  Objet à retirer.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	void UnregisterSaveable(UObject* Saveable);

	/**
	 * Applique la sauvegarde courante à un objet ISFSaveable (ex. acteur créé en cours de partie).
	 * @param Saveable  Objet implémentant ISFSaveable.
	 * @return true si ReadFromSave a été appelée.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	bool RestoreObject(UObject* Saveable);

	/**
	 * Active ou coupe la sauvegarde automatique périodique (ex. coupée dans le menu principal).
	 * @param bEnabled  true pour l'activer.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	void SetAutoSaveEnabled(bool bEnabled);

	/**
	 * Indique si la sauvegarde automatique périodique est active.
	 * @return true si active.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Save")
	bool IsAutoSaveEnabled() const { return bAutoSaveEnabled; }

	/**
	 * Indique si l'écriture sur disque est bloquée : le fichier existant était illisible (ou d'une version plus récente)
	 * et sa copie de secours a échoué. Débloqué par DeleteSaveGame.
	 * @return true si SaveGame n'écrira rien.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Save")
	bool IsSaveWriteBlocked() const { return bWriteBlocked; }

	/**
	 * Temps de jeu restant avant la prochaine sauvegarde automatique.
	 * @return Secondes restantes.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Save")
	float GetTimeUntilAutoSave() const;

	/** Diffusé juste avant la collecte d'une sauvegarde (voir FSFOnSaveGameEventSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Save")
	FSFOnSaveGameEventSignature OnBeforeSave;

	/** Diffusé après l'écriture sur disque (voir FSFOnSaveCompletedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Save")
	FSFOnSaveCompletedSignature OnSaveCompleted;

	/** Diffusé après application d'une sauvegarde aux subsystems (voir FSFOnSaveGameEventSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Save")
	FSFOnSaveGameEventSignature OnAfterLoad;

private:
	/**
	 * Lit le fichier du slot dans CurrentSave, ou crée une sauvegarde vide. Un fichier illisible ou d'une version plus
	 * récente est d'abord copié en secours (BackupUnreadableSave).
	 * @return true si un fichier valide a été lu.
	 */
	bool ReadSaveFromDisk();

	/**
	 * Copie les octets bruts du slot courant dans un slot de secours « <Slot>_Illisible_<date> ».
	 * Bloque toute écriture (bWriteBlocked) si la copie échoue.
	 * @param Reason  Raison écrite dans le log.
	 * @return true si la copie a réussi.
	 */
	bool BackupUnreadableSave(const TCHAR* Reason);

	/** Applique CurrentSave aux subsystems et objets enregistrés, puis diffuse OnAfterLoad. */
	void ApplyToSubsystemsAndRegistered();

	/**
	 * Applique CurrentSave aux acteurs ISFSaveable d'un monde.
	 * @param World  Monde à parcourir.
	 */
	void ApplyToWorldActors(UWorld* World);

	/** Fait écrire tous les UGameInstanceSubsystem ISFSaveable dans CurrentSave. */
	void CollectFromSubsystems();

	/**
	 * Fait écrire les objets inscrits via RegisterSaveable dans CurrentSave.
	 * @param bSkipTearingDownWorlds  true pour ignorer les objets d'un monde en cours de destruction (déjà collectés).
	 */
	void CollectFromRegistered(bool bSkipTearingDownWorlds);

	/**
	 * Fait écrire tous les acteurs ISFSaveable d'un monde dans CurrentSave.
	 * @param World  Monde à parcourir.
	 */
	void CollectFromWorldActors(UWorld* World);

	/**
	 * Indique si un monde est un monde de jeu de notre GameInstance (jeu ou PIE).
	 * @param World  Monde à tester.
	 * @return true si le monde doit être sauvegardé / restauré.
	 */
	bool IsOurGameWorld(const UWorld* World) const;

	/**
	 * Handler de FWorldDelegates::OnWorldInitializedActors : applique la sauvegarde au monde qui démarre.
	 * @param Params  Monde dont les acteurs viennent d'être initialisés.
	 */
	void HandleWorldInitializedActors(const FActorsInitializedParams& Params);

	/**
	 * Handler de FWorldDelegates::OnWorldBeginTearDown : copie l'état des acteurs dans CurrentSave avant destruction du monde.
	 * @param World  Monde détruit.
	 */
	void HandleWorldBeginTearDown(UWorld* World);

	/**
	 * Ticker de la sauvegarde automatique : cumule le temps de jeu non pausé et sauvegarde à l'échéance.
	 * @param DeltaTime  Temps écoulé depuis la dernière frame, en secondes.
	 * @return true pour rester actif.
	 */
	bool TickAutoSave(float DeltaTime);

	/** Sauvegarde courante en mémoire. */
	UPROPERTY(Transient)
	TObjectPtr<USFSaveGame> CurrentSave;

	/** Objets inscrits via RegisterSaveable. */
	TArray<TWeakObjectPtr<UObject>> RegisteredSaveables;

	/** Vrai tant que le fichier lu à l'initialisation n'a pas encore été appliqué aux subsystems. */
	bool bPendingInitialApply = true;

	/** Vrai si l'écriture sur disque est interdite (fichier illisible non sauvegardé en secours). */
	bool bWriteBlocked = false;

	/** Emplacement actif, à partir de 0. */
	int32 ActiveSlotIndex = 0;

	/** Faux dans le menu principal : aucune écriture. Vrai au départ, pour les essais lancés directement dans un niveau. */
	bool bSlotOpen = true;

	/** Sauvegarde automatique périodique active. */
	bool bAutoSaveEnabled = true;

	/** Temps de jeu non pausé cumulé depuis la dernière sauvegarde. */
	float TimeSinceLastSave = 0.f;

	/** Handle du ticker de sauvegarde automatique. */
	FTSTicker::FDelegateHandle AutoSaveTickerHandle;

	/** Handle de l'abonnement à OnWorldInitializedActors. */
	FDelegateHandle WorldInitializedHandle;

	/** Handle de l'abonnement à OnWorldBeginTearDown. */
	FDelegateHandle WorldTearDownHandle;
};
