# Rapport sf-01-core : phase 0, contrats partagés

Branche : `agent/01-core/contrats-phase0`.

Compilation : `Result: Succeeded` dans deux configurations :
- **build normal** (`scripts/Compiler.ps1`) ;
- **reconstruction non-unity complète** : tous les `.cpp` du module touchés, puis `-DisableUnity`. Les 17 sources compilent isolément.

**Tests : 8 tests compilés, aucun exécuté** (lancement de l'éditeur interdit). Les lancer dans l'éditeur avant la fusion (voir « Comment tester »).

## Corrections suite à la revue QA (`revue-agent-01-core-contrats-phase0.md`)

| Point | Correction |
| --- | --- |
| **B1** Outer interdit dans les tests | Les subsystems sont créés avec une `UGameInstance` transitoire comme Outer (`SFCoreTests::MakeTestGameInstance`), ce qui respecte `Within = GameInstance` |
| **M1** Recollecte après EndPlay | `SaveGame()` ne collecte plus les acteurs ni les objets inscrits d'un monde dont `bIsTearingDown` est vrai. Leur dernier état est celui copié par `HandleWorldBeginTearDown`, avant EndPlay. La sauvegarde auto est aussi suspendue pendant la destruction du monde |
| **M2** `DeleteSaveGame` annulé à la fermeture | `DeleteSaveGame` devient « nouvelle partie » : il applique une sauvegarde vierge via `ReadFromSave` aux subsystems, aux objets inscrits et aux acteurs, puis diffuse `OnAfterLoad`. La règle « une sauvegarde vierge ramène à l'état initial » est ajoutée au contrat `ISFSaveable` |
| **M3** Sauvegarde illisible écrasée | Un fichier illisible, ou d'une version supérieure à `CurrentSaveVersion`, est d'abord copié dans `<Slot>_Illisible_<date>` (via `LoadDataFromSlot` / `SaveDataToSlot`). Si la copie échoue, toute écriture est bloquée (`IsSaveWriteBlocked`). Une version inférieure est journalisée : c'est le point d'entrée des futures migrations |
| **m1** Objets inscrits au changement de niveau | `HandleWorldBeginTearDown` collecte aussi les objets inscrits via `RegisterSaveable` |
| **m2** Réentrance de `RegisterDelivery` | La boucle met d'abord tout l'état à jour, sans aucune diffusion. Les délégués partent ensuite, sur des copies. Un test dédié rappelle `RegisterObjective` et `RegisterDelivery` depuis un écouteur |
| **m3** TODO-DESIGN manquants | Ajoutés sur `DepositHP` et `Mass` |
| **m4** Aucun test de sauvegarde | Nouveaux tests : `ComputeSellValue` sur une vraie table et une vraie courbe, aller-retour `WriteToSave` / `ReadFromSave`, remise à zéro par une sauvegarde vierge, enregistrements génériques, `Serialize`/`DeserializeSaveGameProperties` |
| **m5** Ordre de fermeture | Documenté sur `ISFSaveable` : ne jamais vider son état dans `Deinitialize`, `EndPlay` ou `Destroyed` |
| **R1** Périmètre | L'humain confirme l'exception sur `docs/contracts.md` |
| **R2** Boutique | `FSFShopItemRow` gagne trois champs : `PricePerPurchaseMultiplier` (défaut 1.0, 2.0 proposé pour l'extracteur, TODO-DESIGN), `GrantedUpgradeTag` et `GrantedUpgradeLevel`. S'y ajoutent `ComputePrice`, `GrantsUpgrade`, `USFOreLibrary::ComputeShopItemPrice`, ainsi que `RegisterPurchase` / `GetPurchaseCount` dans la progression (comptes sauvegardés dans `USFSaveGame::PurchaseCounts`). On garde `PurityMultiplierCurve` (CurveFloat) et `ShinyMultiplier` (float) : voir « Demandes » pour sf-10 |
| **R3** Réglages du joueur | Rien à faire ici (confié à sf-08) |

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
| `SFSaveable.h` | `ISFSaveable` : `WriteToSave`, `ReadFromSave`, et les règles d'implémentation |
| `SFCoreTypes.h` | `FSFOreInstance` (pureté clampée 0-10), `FSFDeliveryObjective`, `ESFElevatorState` |
| `SFDataTableRows.h` | `FSFOreDefinition` (DT_Ores), `FSFShopItemRow` (DT_ShopItems, avec le prix progressif et l'amélioration accordée) |
| `SFOreLibrary.h` | `MakeOreInstance`, `ClampPurity`, `DoesOreMeetObjective`, `GetOreDefinition`, `ComputeShopItemPrice` |
| `SFGameplayTags.h` | 14 tags natifs (`SFGameplayTags::Ore_Coal`…) |
| `SFCoreSettings.h` | `USFCoreSettings` : tables, formule de vente, sauvegarde (Project Settings > Game > SpellForge) |
| `SFCollision.h` | Constantes des canaux et profils de collision |
| `SFEconomySubsystem.h` | `GetMoney`, `GetTotalMoneyEarned`, `CanAfford`, `AddMoney`, `TrySpend`, `ComputeSellValue`, `SetSellValueSources` (C++), `OnMoneyChanged` |
| `SFProgressionSubsystem.h` | Objectifs de livraison, déblocages, achats, améliorations, 3 délégués |
| `SFEventsSubsystem.h` | `OnOreMined`, `OnOreSold`, `OnElevatorStateChanged`, avec les fonctions `Broadcast…` |
| `SFSaveGame.h` | `USFSaveGame` + `FSFSaveRecord` (enregistrements génériques des autres agents) |
| `SFSaveSubsystem.h` | Voir le détail ci-dessous |

`SFSaveSubsystem.h` contient :
- `SaveGame` et `LoadGame` ;
- `DeleteSaveGame`, qui lance une nouvelle partie ;
- la sauvegarde auto toutes les 15 min de jeu non pausé, et la sauvegarde à la fermeture ;
- la collecte avant EndPlay ;
- la protection des fichiers illisibles.

**Config**
- `DefaultGameplayTags.ini` : ajout des 14 tags du contrat. Les tags existants sont conservés. Le fichier reste en ASCII et en CRLF.
- `DefaultEngine.ini`, section collision uniquement :
  - canaux `SF_Grabbable` (GameTraceChannel2) et `SF_Ore` (GameTraceChannel3) ;
  - profils `SF_Ore`, `SF_Grabbable`, `SF_ElevatorCatch` et `SF_BuildPreview` ;
  - les profils d'overlap du moteur sont ajustés pour ne pas bloquer ces canaux.

**Tests** (`Private/Core/Tests/`, catégorie `Spellforge.Core`)

| Test | Vérifie |
| --- | --- |
| `OreInstance.PurityClamp` | Clamp de la pureté par toutes les voies de création |
| `Economy.AddMoneyTrySpend` | Addition, refus sans effet, délégué |
| `Economy.ComputeSellValue` | Table + courbe transitoires : pureté, brillance, clamp, arrondi, minerai inconnu |
| `Progression.ObjectiveMinPurity` | Comptage avec pureté minimale, déblocage à la quantité |
| `Progression.ReentrantDelivery` | Écouteur qui rappelle `RegisterObjective` et `RegisterDelivery` pendant la diffusion |
| `Shop.ItemPrice` | Prix progressif (225, 450, 900), prix fixe par défaut, amélioration accordée |
| `Save.SubsystemRoundTrip` | Aller-retour économie et progression, puis remise à zéro par une sauvegarde vierge |
| `Save.RecordsAndSerialization` | `FSFSaveRecord`, propriétés `SaveGame` sérialisées, propriété non `SaveGame` ignorée |

**Docs** : `docs/contracts.md` décrit exactement l'implémentation, corrections comprises (exception confirmée par l'humain).

## Contrats utilisés

Tous ceux de `docs/contracts.md`, que cette tâche crée.

Écarts de nom imposés par `AActor` :
- `ISFGrabbable::OnReleased` devient `OnGrabReleased`, car `AActor::OnReleased` est déjà un délégué.
- Le paramètre `Instigator` devient `InteractingActor`, pour ne pas masquer `AActor::Instigator`.

## À faire dans l'éditeur

1. **Lancer les tests (obligatoire avant la fusion).** Ouvrir Tools > Session Frontend > Automation, filtrer `Spellforge.Core` et lancer les 8 tests. Attendu : tous verts, sans `ensure` dans le log.
2. **Vérifier la collision.** Dans Project Settings > Engine > Collision, vérifier :
   - les Object Channels `SF_Grabbable` et `SF_Ore` ;
   - les presets `SF_Ore`, `SF_Grabbable`, `SF_ElevatorCatch` et `SF_BuildPreview`.
3. **Vérifier les tags.** Dans Project Settings > Project > GameplayTags, vérifier la présence de `Ore.*`, `Item.Ingot.Iron`, `Machine.*` et `Upgrade.*`.
4. **Créer `DT_Ores`.** Dans `Content/00_core/Data/`, créer une Data Table de structure **SFOreDefinition** (import de `docs/balancing/DT_Ores.csv` possible). **Le nom de chaque ligne est le tag** : `Ore.Coal`, `Ore.Iron`, `Item.Ingot.Iron`.
5. **Créer `DT_ShopItems`.** Même dossier, structure **SFShopItemRow**. Import de `docs/balancing/DT_ShopItems.csv` possible : les trois nouvelles colonnes prennent leur valeur par défaut si elles sont absentes.
6. **(Facultatif) Créer la courbe de pureté.** Même dossier : CurveFloat `C_PurityMultiplier`, X = pureté 0 à 10, Y = multiplicateur. Sans courbe, le facteur vaut 1.0.
7. **Renseigner les réglages.** Dans Project Settings > Game > **SpellForge**, renseigner `OresTable`, `ShopItemsTable` et `PurityMultiplierCurve`. Le moteur écrit dans `Config/DefaultGame.ini` : à committer.
8. **Couper la sauvegarde auto au menu.** Au menu principal, appeler `Get SFSaveSubsystem` > `SetAutoSaveEnabled(false)`, puis `true` au lancement de la partie.

Aucun Blueprint existant n'est à reparenter.

## Comment tester en jeu

- **Tests automatiques** : voir l'étape 1 ci-dessus.
- **Sauvegarde à la fermeture.**
  1. En PIE, faire `AddMoney(250)`, puis arrêter le PIE.
  2. Vérifier que `Saved/SaveGames/SpellForge_Save.sav` existe.
  3. Relancer : `GetMoney` vaut 250. Le log `LogSFSave` affiche « réussie ».
- **Nouvelle partie (M2).**
  1. En PIE, appeler `DeleteSaveGame` : `GetMoney` vaut 0 immédiatement et le log affiche « Nouvelle partie ».
  2. Arrêter puis relancer le PIE : `GetMoney` vaut toujours 0.
- **Fichier illisible (M3).**
  1. Éditeur fermé, remplacer le contenu de `SpellForge_Save.sav` par quelques octets quelconques.
  2. Lancer le PIE : le log affiche un Warning avec le nom du slot de secours, et le fichier `SpellForge_Save_Illisible_<date>.sav` existe.
- **Sauvegarde auto.** Régler `AutoSaveIntervalSeconds` à 15, jouer 15 s sans pause et vérifier la ligne `LogSFSave`. **Remettre 900 ensuite.**

## Demandes

- **sf-10 (équilibrage)** : adapter les fichiers au contrat retenu.
  - `SellValue.csv` est aujourd'hui une CurveTable (`PurityFactor`, `ShinyFactor`). Le socle garde :
    - un **CurveFloat** pour la pureté (`PurityMultiplierCurve`, une seule courbe X = pureté, Y = facteur) ;
    - un **float** unique pour la brillance (`ShinyMultiplier`, 2.0 aujourd'hui, identique pour toutes les puretés).
  - `DT_ShopItems.csv` : ajouter les colonnes `PricePerPurchaseMultiplier` (2.0 pour `Machine.Drill`, 1.0 ailleurs), `GrantedUpgradeTag` et `GrantedUpgradeLevel`. Exemple : `Upgrade.Pickaxe.Damage.2` donne `(TagName="Upgrade.Pickaxe.Damage")` au niveau 2.
- **sf-05 (boutique)** :
  - achat dans cet ordre : `GetPurchaseCount`, puis `ComputeShopItemPrice`, `TrySpend`, `RegisterPurchase`, et enfin `SetUpgradeLevel(GrantedUpgradeTag, GrantedUpgradeLevel)` si `GrantsUpgrade` ;
  - la zone de livraison appelle `RegisterDelivery` ;
  - pour l'UI, écouter `OnObjectiveProgressChanged`, `OnItemUnlocked` et `USFSaveSubsystem::OnAfterLoad`. `OnItemUnlocked` n'est pas rediffusé au chargement.
- **sf-02 (joueur)** :
  - appeler `ISFGrabbable::Execute_OnGrabReleased` ;
  - passer le pawn en `InteractingActor` ;
  - appliquer les améliorations via `OnUpgradeChanged`, aussi diffusé au chargement et à la nouvelle partie.
- **sf-03 (minage)** :
  - créer les géodes via `MakeOreInstance` ;
  - utiliser le profil `SFCollision::Profile_Ore` ;
  - appeler `BroadcastOreMined`.
- **sf-04 (ascenseur)** :
  - régler le volume de cabine sur `SFCollision::Profile_ElevatorCatch` ;
  - à la vente, appeler `ComputeSellValue`, puis `AddMoney`, puis `BroadcastOreSold` ;
  - diffuser chaque changement d'état via `BroadcastElevatorStateChanged`.
- **sf-06 (construction)** :
  - les constructions se sauvegardent via un gestionnaire `ISFSaveable` qui écrit des `FSFSaveRecord` ;
  - **ne rien vider dans EndPlay ni Deinitialize** ;
  - un `ReadFromSave` sans enregistrement doit retirer les constructions posées (nouvelle partie).
- **sf-08 (UI)** :
  - HUD de l'argent : `OnMoneyChanged` ;
  - menu pause : `SaveGame()` ;
  - « Nouvelle partie » : `DeleteSaveGame()` ;
  - icône de sauvegarde : `OnSaveCompleted` ;
  - alerte si `IsSaveWriteBlocked()` ;
  - réglages du joueur (R3).
- **Orchestrateur** :
  - `Config/DefaultGame.ini` sera modifié par l'éditeur (étape 7) ;
  - aligner le tableau §5 de CLAUDE.md sur la suppression de `Test.h/.cpp` et sur l'exception `docs/contracts.md` (R1) ;
  - suggestion : `IncludeOrderVersion = Unreal5_7` dans les `.Target.cs`.

## TODO-DESIGN

| Valeur | Où | Provisoire |
| --- | --- | --- |
| Multiplicateur de brillance | `USFCoreSettings::ShinyMultiplier` | 2.0 (GDD §7.4) |
| Facteur de pureté | `USFCoreSettings::PurityMultiplierCurve` | aucune courbe, donc 1.0 |
| Multiplicateur de prix par exemplaire | `FSFShopItemRow::PricePerPurchaseMultiplier` | 1.0 par défaut ; 2.0 proposé pour l'extracteur |
| PV et masse par défaut d'un minerai | `FSFOreDefinition::DepositHP`, `Mass` | 100 et 10, remplacés par DT_Ores |
| Argent de départ | non implémenté, 0 | à définir (« mineur endetté » : solde négatif ?) |
