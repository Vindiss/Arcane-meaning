# SpellForge — Contrats partagés

Statut : **implémentés par sf-01-core en phase 0** (branche `agent/01-core/contrats-phase0`). Une fois la phase 0 fusionnée
dans `agents/dev`, ce fichier est gelé : tout changement passe par une tâche dédiée de sf-01-core, avec compatibilité ascendante.

Déclarations dans `Source/Spellforge/Public/Core/`, implémentations dans `Private/Core/`.
Include : `#include "Core/<Fichier>.h"` (la racine `Public/` est dans les chemins d'include du module).

## Interfaces

Toutes en `UINTERFACE(MinimalAPI, BlueprintType)`, fonctions `BlueprintNativeEvent` + `BlueprintCallable` :
implémentables en C++ (`…_Implementation`) comme en Blueprint (Class Settings > Interfaces).
Appel C++ : `ISFxxx::Execute_Fonction(Objet, …)` après `Objet->Implements<USFxxx>()`.

| Contrat | Fichier | Fonctions | Implémenté par | Appelé par |
| --- | --- | --- | --- | --- |
| `ISFInteractable` | `SFInteractable.h` | `Interact(AActor* InteractingActor)`, `GetInteractionText() const -> FText`, `CanInteract(AActor* InteractingActor) const -> bool` | levier d'ascenseur (04), parchemin et zones de boutique (05), machines (06) | joueur (02) |
| `ISFGrabbable` | `SFGrabbable.h` | `CanBeGrabbed() const -> bool`, `OnGrabbed(AActor* Grabber)`, `OnGrabReleased(FVector Velocity)` | géodes et lingots (03), objets de construction (06) | joueur (02) |
| `ISFMineable` | `SFMineable.h` | `ApplyMiningDamage(float Damage, float ShinyChance, AActor* Source) -> bool` | gisements (03) | pioche (02), foreuse (03) |
| `ISFSellable` | `SFSellable.h` | `GetOreInstance() const -> FSFOreInstance` | géodes et lingots (03, 06) | ascenseur (04), zone de livraison (05) |
| `ISFSaveable` | `SFSaveable.h` | `WriteToSave(USFSaveGame*)`, `ReadFromSave(const USFSaveGame*)` | subsystems et acteurs persistants | sauvegarde (01) |

Écarts de nom par rapport à la version initiale du contrat (conflits avec `AActor`) :
- `ISFGrabbable::OnReleased` s'appelle **`OnGrabReleased`** : `AActor` possède déjà un délégué membre `OnReleased`.
- Le paramètre `Instigator` de `ISFInteractable` s'appelle **`InteractingActor`** : `Instigator` masquerait `AActor::Instigator`.

## Structs et données

| Contrat | Fichier | Champs | Aides |
| --- | --- | --- | --- |
| `FSFOreInstance` | `SFCoreTypes.h` | `FGameplayTag OreType`, `int32 Purity` (0-10), `bool bShiny`, `float Temperature` | `PurityMin = 0`, `PurityMax = 10`, constructeur `(Tag, Purity, bShiny, Temperature)` qui clampe, `ClampPurity`, `SetPurity`, `GetClampedPurity`, `IsValid` |
| `FSFDeliveryObjective` | `SFCoreTypes.h` | `FGameplayTag OreType`, `int32 Quantity`, `int32 MinPurity` | `RequiresDelivery()` (tag valide et quantité > 0), `IsSatisfiedBy(Ore)` (`Ore.OreType.MatchesTag(OreType)` et pureté >= MinPurity) |
| `FSFOreDefinition` (ligne de `DT_Ores`) | `SFDataTableRows.h` | `FText DisplayName`, `int32 Floor`, `float DepositHP`, `float Mass`, `float BasePrice`, `bool bSmeltable`, `bool bFragile`, `bool bNoGravity`, `TSoftObjectPtr<UStaticMesh> CoreMesh`, `FLinearColor CoreColor` | **Nom de ligne = nom complet du tag** (`Ore.Coal`, `Item.Ingot.Iron`) |
| `FSFShopItemRow` (ligne de `DT_ShopItems`) | `SFDataTableRows.h` | `FName ItemId`, `FText DisplayName`, `int32 Floor`, `int32 Price`, `FSFDeliveryObjective UnlockObjective`, `TSoftClassPtr<AActor> ItemClass`, `float PricePerPurchaseMultiplier` (défaut 1.0), `FGameplayTag GrantedUpgradeTag`, `int32 GrantedUpgradeLevel` | `GetEffectiveItemId(RowName)` : `ItemId`, ou le nom de ligne si `ItemId` est vide. `ComputePrice(PurchaseCount)` : `Price × PricePerPurchaseMultiplier ^ PurchaseCount`, arrondi, plafonné à 10^18. `GrantsUpgrade()` : `GrantedUpgradeTag` valide |
| `FSFSaveRecord` | `SFSaveGame.h` | `FName RecordId`, `FName Category`, `TSoftClassPtr<AActor> ActorClass`, `FTransform Transform`, `TArray<uint8> Payload`, `TMap<FName, FString> Values` | Enregistrement générique d'un objet persistant d'un autre agent |

Les champs `DepositHP` (100) et `Mass` (10) de `FSFOreDefinition` et `PricePerPurchaseMultiplier` (1.0) de
`FSFShopItemRow` ont des valeurs par défaut provisoires (`TODO-DESIGN`). Les vraies valeurs viennent des DataTables.
Proposition à valider : `PricePerPurchaseMultiplier` = 2.0 pour l'extracteur automatique.

`FSFShopItemRow` décrit l'article, mais l'achat est réalisé par la boutique (sf-05) dans cet ordre :
1. lire `GetPurchaseCount` et calculer le prix avec `ComputeShopItemPrice` ;
2. encaisser avec `TrySpend` ;
3. enregistrer l'achat avec `RegisterPurchase` ;
4. si l'article accorde une amélioration (`GrantsUpgrade`), appeler `SetUpgradeLevel(GrantedUpgradeTag, GrantedUpgradeLevel)`.

Une pureté hors de [0, 10] n'est jamais stockée par les fonctions du socle. Pour créer une instance :
`USFOreLibrary::MakeOreInstance` (Blueprint) ou le constructeur de `FSFOreInstance` (C++).

### `USFOreLibrary` (`SFOreLibrary.h`, Blueprint Function Library)

- `MakeOreInstance(OreType, Purity, bShiny, Temperature) -> FSFOreInstance` : clampe la pureté.
- `ClampPurity(int32) -> int32`.
- `DoesOreMeetObjective(Ore, Objective) -> bool`.
- `GetOreDefinition(OreType, OutDefinition) -> bool` : lit `DT_Ores` (réglages projet).
- `ComputeShopItemPrice(ShopItem, PurchaseCount) -> int64` : prix du prochain exemplaire d'un article.

## Enums

- `ESFElevatorState` (`SFCoreTypes.h`) : `Receiving`, `GoingUp`, `Selling`, `GoingDown`.

## Gameplay Tags

Déclarés deux fois : en natif (`SFGameplayTags.h/.cpp`, namespace `SFGameplayTags`) et dans `Config/DefaultGameplayTags.ini`.

| Tag | Constante C++ |
| --- | --- |
| `Ore.Coal`, `Ore.Iron` | `SFGameplayTags::Ore_Coal`, `Ore_Iron` |
| `Item.Ingot.Iron` | `Item_Ingot_Iron` |
| `Machine.WindStone`, `Machine.Campfire`, `Machine.Plate` | `Machine_WindStone`, `Machine_Campfire`, `Machine_Plate` |
| `Upgrade.Pickaxe.Damage`, `Upgrade.Pickaxe.Shiny` | `Upgrade_Pickaxe_Damage`, `Upgrade_Pickaxe_Shiny` |
| `Upgrade.Drill.Damage`, `Upgrade.Drill.Shiny` | `Upgrade_Drill_Damage`, `Upgrade_Drill_Shiny` |
| `Upgrade.Throw.Power` | `Upgrade_Throw_Power` |
| `Upgrade.Build.Grid`, `Upgrade.Build.Stabilization` | `Upgrade_Build_Grid`, `Upgrade_Build_Stabilization` |
| `Upgrade.Floor.2` | `Upgrade_Floor_2` |

Les tags qui existaient déjà (`Object.Freeze`, `Player.Equipped`, `Player.FreezeObject`, `Player.GrabbedObject`,
`Player.RotatingObject`) sont conservés. Ils ne font pas partie du contrat.

## Réglages projet : `USFCoreSettings` (`SFCoreSettings.h`)

Dans l'éditeur : Project Settings > Game > SpellForge. Stockés dans `Config/DefaultGame.ini`. Lecture C++ : `GetDefault<USFCoreSettings>()`.

| Réglage | Défaut | Rôle |
| --- | --- | --- |
| `OresTable` | vide | `DT_Ores` (lignes `FSFOreDefinition`) |
| `ShopItemsTable` | vide | `DT_ShopItems` (lignes `FSFShopItemRow`) |
| `PurityMultiplierCurve` | vide (facteur 1.0) | `CurveFloat` : X = pureté, Y = multiplicateur de prix. `TODO-DESIGN` |
| `ShinyMultiplier` | 2.0 | `float` : multiplicateur de prix d'un minerai brillant, indépendant de la pureté. `TODO-DESIGN` |
| `AutoSaveIntervalSeconds` | 900 | Intervalle de la sauvegarde automatique (temps de jeu non pausé) |
| `SaveSlotName` / `SaveUserIndex` | `SpellForge_Save` / 0 | Slot de sauvegarde |

## Subsystems (`UGameInstanceSubsystem`)

Accès C++ : `GetGameInstance()->GetSubsystem<USFxxx>()`. Accès Blueprint : nœud « Get SFxxx ».

### `USFEconomySubsystem` (`SFEconomySubsystem.h`). Squelette : 01. Logique fine : 04.

| API | Comportement |
| --- | --- |
| `GetMoney() -> int64` | Solde |
| `GetTotalMoneyEarned() -> int64` | Somme de tous les `AddMoney` (GDD §18.1) |
| `CanAfford(int64) -> bool` | `Amount >= 0 && Money >= Amount` |
| `AddMoney(int64)` | Ajoute si `Amount > 0`, sinon ignore |
| `TrySpend(int64) -> bool` | Débite si possible ; en cas de refus, renvoie `false` sans toucher au solde |
| `ComputeSellValue(const FSFOreInstance&) -> int64` | `BasePrice` (DT_Ores) × courbe de pureté × `ShinyMultiplier` si brillant, arrondi ; 0 si le minerai est inconnu |
| `SetSellValueSources(UDataTable*, UCurveFloat*)` | C++ uniquement : remplace la table et la courbe des réglages projet (tests, debug) |
| `OnMoneyChanged(int64 NewMoney, int64 Delta)` | Délégué diffusé à chaque variation non nulle, y compris au chargement |

Implémente `ISFSaveable` (champs `Money` et `TotalMoneyEarned`). Une sauvegarde vierge remet les deux à 0.

### `USFProgressionSubsystem` (`SFProgressionSubsystem.h`). Squelette : 01. Logique fine : 05.

| API | Comportement |
| --- | --- |
| `RegisterObjective(FName ItemId, const FSFDeliveryObjective&)` | Enregistre ou remplace un objectif ; s'il ne demande aucune livraison, l'article est débloqué d'office, sans délégué |
| `RegisterObjectivesFromTable(const UDataTable*) -> int32` | Enregistre les objectifs d'une table `FSFShopItemRow`. Appelée automatiquement à l'initialisation avec `ShopItemsTable` |
| `RegisterDelivery(const FSFOreInstance&) -> int32` | +1 sur chaque objectif non atteint satisfait (`IsSatisfiedBy`), une fois par objectif ; débloque l'article à la quantité requise. Renvoie le nombre d'objectifs crédités. Les délégués sont diffusés **après** la mise à jour : un écouteur peut rappeler `RegisterDelivery` ou `RegisterObjective` |
| `GetObjectiveProgress(FName) -> int32` | Unités valides livrées |
| `GetObjective(FName, FSFDeliveryObjective&) -> bool` | Lit l'objectif |
| `IsItemUnlocked(FName) -> bool` | Article débloqué |
| `UnlockItem(FName)` | Déblocage direct (récompense, debug) |
| `RegisterPurchase(FName) -> int32` | +1 exemplaire acheté ; renvoie le nouveau total. N'encaisse rien et n'accorde aucune amélioration |
| `GetPurchaseCount(FName) -> int32` | Exemplaires achetés (0 par défaut) |
| `GetUpgradeLevel(FGameplayTag) -> int32` | 0 par défaut |
| `SetUpgradeLevel(FGameplayTag, int32)` | Niveau clampé à >= 0 |
| `OnItemUnlocked(FName ItemId)` | Délégué diffusé par `RegisterDelivery` et `UnlockItem`, **pas** au chargement |
| `OnUpgradeChanged(FGameplayTag UpgradeTag, int32 NewLevel)` | Délégué diffusé par `SetUpgradeLevel` et au chargement, pour chaque niveau modifié |
| `OnObjectiveProgressChanged(FName ItemId, int32 Delivered, int32 Required)` | Délégué diffusé à chaque livraison comptée |

Implémente `ISFSaveable` (champs `ObjectiveProgress`, `UnlockedItems`, `PurchaseCounts` et `UpgradeLevels`).
Une sauvegarde vierge remet tout à zéro ; seuls les articles sans livraison restent débloqués.

### `USFEventsSubsystem` (`SFEventsSubsystem.h`). Squelette : 01. Émis par 03 et 04, écouté par 08 et 09.

| Émetteur (fonction) | Délégué |
| --- | --- |
| `BroadcastOreMined(const FSFOreInstance&, AActor* Deposit)` | `OnOreMined(const FSFOreInstance& Ore, AActor* Deposit)` |
| `BroadcastOreSold(const FSFOreInstance&, int64 Value)` | `OnOreSold(const FSFOreInstance& Ore, int64 Value)` (ne crédite pas l'argent) |
| `BroadcastElevatorStateChanged(ESFElevatorState)` | `OnElevatorStateChanged(ESFElevatorState NewState)` |

`GetLastElevatorState()` renvoie le dernier état diffusé (`Receiving` par défaut).

### `USFSaveSubsystem` (`SFSaveSubsystem.h`). Squelette et logique : 01.

| API | Comportement |
| --- | --- |
| `SaveGame() -> bool` | Collecte via `ISFSaveable`, puis écrit sur disque |
| `LoadGame() -> bool` | Relit le fichier et l'applique aux subsystems, aux objets enregistrés et aux acteurs du monde courant |
| `HasSaveGame() -> bool` | Indique si un fichier existe pour l'emplacement actif |
| `HasAnySaveGame() -> bool` | Indique si au moins un emplacement est occupé |
| `OpenSlot(int32) -> bool` | Rend un emplacement actif et le charge |
| `StartNewGame() -> bool` | Ouvre le premier emplacement libre, sans toucher aux autres |
| `DeleteSlot(int32) -> bool` | Efface un emplacement |
| `GetSlotInfo(int32) -> FSFSaveSlotInfo`, `GetSlotCount()`, `GetSlotName(int32)` | Résumé des emplacements (`SaveSlotCount`, 4 par défaut) |
| `CloseActiveSlot()` | Menu principal : plus aucune écriture jusqu'à `OpenSlot` |
| `DeleteSaveGame() -> bool` | **Nouvelle partie** : supprime le fichier, applique une sauvegarde vierge (`ReadFromSave`) aux subsystems, aux objets inscrits et aux acteurs du monde courant, puis diffuse `OnAfterLoad`. Renvoie true si aucun fichier ne subsiste |
| `IsSaveWriteBlocked() -> bool` | Vrai si l'écriture est bloquée (fichier illisible et copie de secours impossible) |
| `GetCurrentSave() -> USFSaveGame*` | Sauvegarde en mémoire |
| `RegisterSaveable(UObject*)`, `UnregisterSaveable(UObject*)` | Pour un objet `ISFSaveable` qui n'est ni un subsystem de GameInstance ni un acteur |
| `RestoreObject(UObject*) -> bool` | Applique la sauvegarde à un objet créé en cours de partie |
| `SetAutoSaveEnabled(bool)`, `IsAutoSaveEnabled()`, `GetTimeUntilAutoSave()` | Sauvegarde auto |
| `OnBeforeSave(USFSaveGame*)`, `OnSaveCompleted(USFSaveGame*, bool bSuccess)`, `OnAfterLoad(USFSaveGame*)` | Délégués |

Qui est sauvegardé : chaque `UGameInstanceSubsystem` qui implémente `ISFSaveable`, chaque acteur `ISFSaveable` du monde de jeu,
et chaque objet enregistré via `RegisterSaveable`.

Quand :
- **Sauvegarde automatique** toutes les `AutoSaveIntervalSeconds` de jeu non pausé.
- **À la fermeture** : `Deinitialize` de la GameInstance, c'est-à-dire quitter le jeu ou arrêter le PIE.
- **Sur demande** : `SaveGame()`, appelée par le menu pause.
- **Changement de niveau** : à la destruction d'un monde de jeu, l'état des acteurs et des objets inscrits est copié
  en mémoire, sans écriture sur disque, **avant leur EndPlay**. Ensuite, les objets d'un monde en cours de destruction
  ne sont plus jamais recollectés : la sauvegarde de fermeture ne peut pas écraser leur état par celui d'après EndPlay.

Restauration :
1. Le fichier est lu au démarrage de la GameInstance.
2. Il est appliqué aux subsystems quand les acteurs du premier monde de jeu sont initialisés.
3. À chaque monde de jeu, les acteurs `ISFSaveable` reçoivent `ReadFromSave` **avant leur BeginPlay**.

Fichier illisible, ou d'une version plus récente que `USFSaveGame::CurrentSaveVersion` :
- il est copié dans le slot `<SaveSlotName>_Illisible_<date>` avant toute écriture, puis la partie repart de zéro ;
- si la copie échoue, toute écriture est bloquée pour la session (`IsSaveWriteBlocked`), jusqu'à un `DeleteSaveGame`.

Règles pour les implémentations de `ISFSaveable` (rappelées dans `SFSaveable.h`) :
- `ReadFromSave` **remplace** l'état de l'objet. Une sauvegarde vierge doit le ramener à son état de nouvelle partie.
- Ne jamais vider son état dans `Deinitialize` (subsystems) ni dans `EndPlay` / `Destroyed` (acteurs) : l'ordre de
  fermeture n'est pas garanti.

### `USFSaveGame` (`SFSaveGame.h`)

- **Champs du socle** : `SaveVersion`, `SavedAtUtc`, `Money`, `TotalMoneyEarned`, `ObjectiveProgress`, `UnlockedItems`,
  `PurchaseCounts` et `UpgradeLevels`.
- **Enregistrements des autres systèmes** : `Records` (`TMap<FName, FSFSaveRecord>`), manipulés avec `SetRecord`, `FindRecord`,
  `RemoveRecord`, `GetRecordsInCategory` et `RemoveRecordsInCategory`.
- **Aides** :
  - `MakeActorRecordId(Actor)` : chemin du niveau + nom de l'acteur, stable pour un acteur placé dans un niveau ;
  - `SerializeSaveGameProperties(Object)` et `DeserializeSaveGameProperties(Object, Payload)` : propriétés `UPROPERTY(SaveGame)`.
- Les réglages du joueur (souris, FOV, volumes) relèvent de `UGameUserSettings`, pas de cette sauvegarde.

## Collision (`Config/DefaultEngine.ini`, constantes C++ dans `SFCollision.h`)

| Élément | Réglage | Constante C++ |
| --- | --- | --- |
| Canal objet `SF_Grabbable` | `ECC_GameTraceChannel2`, Block par défaut | `SFCollision::Channel_Grabbable` |
| Canal objet `SF_Ore` | `ECC_GameTraceChannel3`, Block par défaut | `SFCollision::Channel_Ore` |
| Profil `SF_Ore` | Type d'objet `SF_Ore`, QueryAndPhysics, bloque tout | `SFCollision::Profile_Ore` |
| Profil `SF_Grabbable` | Type d'objet `SF_Grabbable`, QueryAndPhysics, bloque tout | `SFCollision::Profile_Grabbable` |
| Profil `SF_ElevatorCatch` | Type d'objet WorldDynamic, QueryOnly, ignore tout sauf `SF_Ore` et `SF_Grabbable` (Overlap) | `SFCollision::Profile_ElevatorCatch` |
| Profil `SF_BuildPreview` | Type d'objet WorldDynamic, QueryOnly, Overlap partout sauf Pawn, Visibility et Camera (Ignore) | `SFCollision::Profile_BuildPreview` |

`ECC_GameTraceChannel1` reste le canal `Projectile`, qui existait déjà.

Les profils de chevauchement du moteur sont ajustés pour ne pas bloquer les nouveaux canaux :
- `Trigger`, `OverlapAll`, `OverlapAllDynamic` et `UI` → Overlap sur `SF_Grabbable` et `SF_Ore` ;
- `OverlapOnlyPawn` et `Spectator` → Ignore.
