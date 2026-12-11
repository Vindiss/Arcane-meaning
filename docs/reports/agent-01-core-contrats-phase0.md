# Rapport sf-01-core : phase 0, contrats partagés

Branche : `agent/01-core/contrats-phase0`. Compilation : `Result: Succeeded`, en build normal et en non-unity (`-DisableUnity`).
Le build non-unity vérifie que chaque `.cpp` inclut bien ce qu'il utilise.

## Ce qui change

**Module**
- `Spellforge.Build.cs` : ajout des dépendances publiques `EnhancedInput`, `GameplayTags`, `PhysicsCore`, `UMG`, `Niagara` et `DeveloperSettings`, et de `Public/` comme racine d'include.
- Suppression de la classe vide `Test` (`Public/Test.h`, `Private/Test.cpp`).

**Contrats** (`Public/Core/` pour les déclarations, `Private/Core/` pour les implémentations)

| Fichier | Contenu |
| --- | --- |
| `SFInteractable.h` | `ISFInteractable` : `Interact`, `GetInteractionText`, `CanInteract` |
| `SFGrabbable.h` | `ISFGrabbable` : `CanBeGrabbed`, `OnGrabbed`, `OnGrabReleased` |
| `SFMineable.h` | `ISFMineable` : `ApplyMiningDamage` |
| `SFSellable.h` | `ISFSellable` : `GetOreInstance` |
| `SFSaveable.h` | `ISFSaveable` : `WriteToSave`, `ReadFromSave` |
| `SFCoreTypes.h` | `FSFOreInstance` (pureté clampée 0-10), `FSFDeliveryObjective`, `ESFElevatorState` |
| `SFDataTableRows.h` | `FSFOreDefinition` (DT_Ores), `FSFShopItemRow` (DT_ShopItems) |
| `SFOreLibrary.h` | `MakeOreInstance`, `ClampPurity`, `DoesOreMeetObjective`, `GetOreDefinition` |
| `SFGameplayTags.h` | 14 tags natifs (`SFGameplayTags::Ore_Coal`…) |
| `SFCoreSettings.h` | `USFCoreSettings` : tables, formule de vente, sauvegarde (Project Settings > Game > SpellForge) |
| `SFCollision.h` | Constantes des canaux et profils de collision |
| `SFEconomySubsystem.h` | `GetMoney`, `GetTotalMoneyEarned`, `CanAfford`, `AddMoney`, `TrySpend`, `ComputeSellValue`, `OnMoneyChanged` |
| `SFProgressionSubsystem.h` | Objectifs de livraison, déblocages, améliorations, 3 délégués |
| `SFEventsSubsystem.h` | `OnOreMined`, `OnOreSold`, `OnElevatorStateChanged`, avec les fonctions `Broadcast…` |
| `SFSaveGame.h` | `USFSaveGame` + `FSFSaveRecord` (enregistrements génériques des autres agents) |
| `SFSaveSubsystem.h` | `SaveGame`, `LoadGame`, sauvegarde auto 15 min de jeu non pausé, sauvegarde à la fermeture, collecte via `ISFSaveable` |

**Config**
- `DefaultGameplayTags.ini` : ajout des 14 tags du contrat. Les tags existants sont conservés. Le fichier reste en ASCII et en CRLF.
- `DefaultEngine.ini`, section collision uniquement :
  - canaux `SF_Grabbable` (GameTraceChannel2) et `SF_Ore` (GameTraceChannel3) ;
  - profils `SF_Ore`, `SF_Grabbable`, `SF_ElevatorCatch` et `SF_BuildPreview` ;
  - les profils `Trigger`, `OverlapAll`, `OverlapAllDynamic`, `UI`, `OverlapOnlyPawn` et `Spectator` sont ajustés pour que les triggers existants ne bloquent pas les géodes.

**Tests** (`Private/Core/Tests/`)
- `Spellforge.Core.OreInstance.PurityClamp`
- `Spellforge.Core.Economy.AddMoneyTrySpend`
- `Spellforge.Core.Progression.ObjectiveMinPurity`

**Docs** : `docs/contracts.md` est réécrit pour décrire exactement l'implémentation (exception validée par l'humain).

## Contrats utilisés

Tous ceux de `docs/contracts.md`, que cette tâche crée.

Écarts de nom par rapport à la première version du contrat, imposés par `AActor` :
- `ISFGrabbable::OnReleased` devient `OnGrabReleased`, car `AActor::OnReleased` est déjà un délégué membre.
- Le paramètre `Instigator` devient `InteractingActor`, pour ne pas masquer `AActor::Instigator`.

Ajouts validés :
- `GetTotalMoneyEarned`, `CanAfford` ;
- `OnObjectiveProgressChanged`, `RegisterObjective`, `RegisterObjectivesFromTable`, `GetObjective`, `UnlockItem` ;
- `GetLastElevatorState` ;
- `USFCoreSettings`, `USFOreLibrary`, `FSFSaveRecord`, les délégués de sauvegarde et `SFCollision.h`.

## À faire dans l'éditeur

1. **Vérifier la collision.** Ouvrir le projet ; si l'éditeur propose de recompiler le module, accepter. Dans Project Settings > Engine > Collision, vérifier :
   - les Object Channels `SF_Grabbable` et `SF_Ore` ;
   - les presets `SF_Ore`, `SF_Grabbable`, `SF_ElevatorCatch` et `SF_BuildPreview`.
2. **Vérifier les tags.** Dans Project Settings > Project > GameplayTags, vérifier la présence de `Ore.*`, `Item.Ingot.Iron`, `Machine.*` et `Upgrade.*`.
3. **Créer `DT_Ores`.** Dans le Content Browser, ouvrir `Content/00_core/`, créer un dossier `Data`, puis Clic droit > Miscellaneous > Data Table, avec la structure de ligne **SFOreDefinition**. Nommer l'asset `DT_Ores`. Créer trois lignes **dont le nom est exactement le tag** :
   - `Ore.Coal`
   - `Ore.Iron`
   - `Item.Ingot.Iron`

   Remplir `BasePrice`, `Mass`, `DepositHP`, etc. (sf-10 fournira les valeurs).
4. **Créer `DT_ShopItems`.** Même dossier, structure de ligne **SFShopItemRow**. Les lignes seront remplies par sf-05.
5. **(Facultatif) Créer la courbe de pureté.** Dans le même dossier : Clic droit > Miscellaneous > Curve > CurveFloat, nommée `C_PurityMultiplier`. X = pureté 0 à 10, Y = multiplicateur. Sans courbe, le facteur vaut 1.0.
6. **Renseigner les réglages.** Dans Project Settings > Game > **SpellForge** :
   - `OresTable` = DT_Ores ;
   - `ShopItemsTable` = DT_ShopItems ;
   - `PurityMultiplierCurve` = C_PurityMultiplier, si elle a été créée.

   Le moteur écrit ces valeurs dans `Config/DefaultGame.ini` : à committer.
7. **Couper la sauvegarde auto au menu.** Dans le Level Blueprint de `LVL_Menu` (ou le widget du menu principal), appeler `Get SFSaveSubsystem` > `SetAutoSaveEnabled(false)`, puis `true` au lancement de la partie. Sans cela, la sauvegarde auto tourne aussi au menu ; c'est sans danger, mais inutile.

Aucun Blueprint existant n'est à reparenter pour cette tâche.

## Comment tester en jeu

- **Tests automatiques.** Ouvrir Tools > Session Frontend > Automation, filtrer `Spellforge.Core`, lancer les 3 tests. Ils doivent tous être verts.
- **Économie.** Dans le Level Blueprint de test, sur BeginPlay :
  1. `Get SFEconomySubsystem` > `Bind Event to OnMoneyChanged` > `Print String` (NewMoney) ;
  2. puis `AddMoney(100)`, `TrySpend(30)` et `TrySpend(1000)`.

  Attendu : affichage de 100, puis de 70, et rien pour le troisième appel, dont le retour vaut false.
- **Sauvegarde.**
  1. Lancer le PIE, faire `AddMoney(250)`, puis arrêter le PIE.
  2. Vérifier que `Saved/SaveGames/SpellForge_Save.sav` existe.
  3. Relancer le PIE : `GetMoney` vaut 250. Le log `LogSFSave` affiche « Sauvegarde 'SpellForge_Save' : réussie ».
- **Sauvegarde auto.** Régler temporairement `AutoSaveIntervalSeconds` à 15 dans les réglages SpellForge, jouer 15 s sans pause, puis vérifier la ligne `LogSFSave`. **Remettre 900 ensuite.**

## Demandes

- **sf-02 (joueur)** :
  - appeler `ISFGrabbable::Execute_OnGrabReleased` (et non `OnReleased`) ;
  - passer le pawn en `InteractingActor` ;
  - appliquer les améliorations via `USFProgressionSubsystem::OnUpgradeChanged`, qui est aussi diffusé au chargement.
- **sf-03 (minage)** :
  - créer les géodes avec `USFOreLibrary::MakeOreInstance` ou le constructeur de `FSFOreInstance`, pour garantir le clamp ;
  - utiliser le profil `SFCollision::Profile_Ore` ;
  - appeler `USFEventsSubsystem::BroadcastOreMined`.
- **sf-04 (ascenseur)** :
  - régler le volume de cabine sur `SFCollision::Profile_ElevatorCatch` ;
  - à la vente, appeler `ComputeSellValue`, puis `AddMoney`, puis `BroadcastOreSold` ;
  - diffuser chaque changement d'état via `BroadcastElevatorStateChanged`.
- **sf-05 (boutique)** :
  - la zone de livraison appelle `RegisterDelivery` ;
  - l'achat appelle `TrySpend(Price)` ;
  - pour l'UI, écouter `OnObjectiveProgressChanged`, `OnItemUnlocked` et `USFSaveSubsystem::OnAfterLoad`. `OnItemUnlocked` n'est pas rediffusé au chargement.
- **sf-06 (construction)** :
  - les constructions posées se sauvegardent via un gestionnaire `ISFSaveable` qui écrit des `FSFSaveRecord`, de catégorie `Building` par exemple, avec `ActorClass` et `Transform` ;
  - au chargement, ce gestionnaire les fait réapparaître ;
  - `SerializeSaveGameProperties` sert pour les `UPROPERTY(SaveGame)`.
- **sf-08 (UI)** :
  - HUD de l'argent : `OnMoneyChanged`, plus `GetMoney()` à l'ouverture ;
  - menu pause : `USFSaveSubsystem::SaveGame()` ;
  - icône de sauvegarde : `OnSaveCompleted`.
- **Orchestrateur** :
  - `Config/DefaultGame.ini` sera modifié par l'éditeur à l'étape 6 ci-dessus. Ce fichier n'appartient à aucun agent : à fusionner par l'humain.
  - Suggestion : passer `IncludeOrderVersion` à `Unreal5_7` dans les `.Target.cs` (avertissement UBT). Ces fichiers ne sont pas dans mon périmètre.

## TODO-DESIGN

| Valeur | Où | Provisoire |
| --- | --- | --- |
| Multiplicateur de brillance | `USFCoreSettings::ShinyMultiplier` | 2.0 (GDD §7.4) |
| Facteur de pureté | `USFCoreSettings::PurityMultiplierCurve` | aucune courbe, donc 1.0 pour toute pureté |
| Contenu de DT_Ores (prix, masse, PV) | asset à créer | — (sf-10) |
| Argent de départ | non implémenté, 0 | à définir (« mineur endetté » : solde de départ négatif ?) |
