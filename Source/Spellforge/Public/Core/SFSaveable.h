// SpellForge - contrat partagé (sf-01-core). Voir docs/contracts.md.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "SFSaveable.generated.h"

class USFSaveGame;

/** Interface UObject (réflexion) de ISFSaveable. Ne pas utiliser directement : voir ISFSaveable. */
UINTERFACE(MinimalAPI, BlueprintType)
class USFSaveable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Objet persistant : subsystems, acteurs du monde, gestionnaires d'un autre agent.
 * Appelée par USFSaveSubsystem sur :
 *  - chaque UGameInstanceSubsystem qui l'implémente ;
 *  - chaque acteur du monde de jeu qui l'implémente ;
 *  - chaque objet enregistré via USFSaveSubsystem::RegisterSaveable.
 *
 * Règles pour les implémentations :
 *  - ReadFromSave REMPLACE l'état de l'objet par celui de la sauvegarde. Une sauvegarde vierge (pas de champ, pas
 *    d'enregistrement pour l'objet) doit ramener l'objet à son état de nouvelle partie : c'est ainsi que
 *    USFSaveSubsystem::DeleteSaveGame remet le jeu à zéro.
 *  - Ne jamais vider son état dans Deinitialize (subsystems) ni dans EndPlay / Destroyed (acteurs) : l'ordre de
 *    fermeture n'est pas garanti, et la sauvegarde de fermeture peut lire l'objet après coup.
 *  - Les acteurs sont collectés au début de la destruction de leur monde (avant EndPlay), puis ignorés.
 */
class SPELLFORGE_API ISFSaveable
{
	GENERATED_BODY()

public:
	/**
	 * Écrit l'état de l'objet dans la sauvegarde. Déclenché par USFSaveSubsystem avant chaque écriture sur disque
	 * (sauvegarde manuelle, automatique, à la fermeture) et à la destruction du monde de jeu.
	 * Les acteurs utilisent en général USFSaveGame::SetRecord avec un identifiant stable.
	 * @param SaveGame  Sauvegarde à remplir (jamais nulle).
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SpellForge|Save")
	void WriteToSave(USFSaveGame* SaveGame);

	/**
	 * Restaure l'état de l'objet depuis la sauvegarde. Déclenché par USFSaveSubsystem après un chargement,
	 * à l'initialisation des acteurs d'un monde de jeu, ou via USFSaveSubsystem::RestoreObject.
	 * @param SaveGame  Sauvegarde à lire (jamais nulle).
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "SpellForge|Save")
	void ReadFromSave(const USFSaveGame* SaveGame);
};
