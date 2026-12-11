# SpellForge — Contrats partagés

Statut : **à implémenter par sf-01-core en phase 0**. Une fois la phase 0 fusionnée dans `agents/dev`, ce fichier est gelé :
tout changement passe par une tâche dédiée de sf-01-core.

Tous les fichiers sont dans `Source/Spellforge/Public/Core/` (déclarations) et `Private/Core/` (implémentations).

## Interfaces

| Contrat | Fonctions | Implémenté par | Appelé par |
| --- | --- | --- | --- |
| `ISFInteractable` | `Interact(AActor* Instigator)`, `GetInteractionText() -> FText`, `CanInteract(AActor* Instigator) -> bool` | levier d'ascenseur (04), parchemin et zones de boutique (05), machines (06) | joueur (02) |
| `ISFGrabbable` | `CanBeGrabbed() -> bool`, `OnGrabbed(AActor* Grabber)`, `OnReleased(FVector Velocity)` | géodes et lingots (03), objets de construction (06) | joueur (02) |
| `ISFMineable` | `ApplyMiningDamage(float Damage, float ShinyChance, AActor* Source) -> bool` | gisements (03) | pioche (02), foreuse (03) |
| `ISFSellable` | `GetOreInstance() -> FSFOreInstance` | géodes et lingots (03, 06) | ascenseur (04), zone de livraison (05) |
| `ISFSaveable` | `WriteToSave(USFSaveGame*)`, `ReadFromSave(const USFSaveGame*)` | chaque subsystem ou acteur persistant | sauvegarde (01) |

Toutes en `UINTERFACE(BlueprintType)` avec fonctions `BlueprintNativeEvent`, pour être implémentables en C++ comme en Blueprint.

## Structs et données

| Contrat | Champs |
| --- | --- |
| `FSFOreInstance` | `FGameplayTag OreType`, `int32 Purity` (0-10, clampé), `bool bShiny`, `float Temperature` (lingots chauds) |
| `FSFOreDefinition` (ligne de DataTable `DT_Ores`) | `FText DisplayName`, `int32 Floor`, `float DepositHP`, `float Mass`, `float BasePrice`, `bool bSmeltable`, `bool bFragile`, `bool bNoGravity`, `TSoftObjectPtr<UStaticMesh> CoreMesh`, `FLinearColor CoreColor` |
| `FSFDeliveryObjective` | `FGameplayTag OreType`, `int32 Quantity`, `int32 MinPurity` |
| `FSFShopItemRow` (ligne de DataTable `DT_ShopItems`) | `FName ItemId`, `FText DisplayName`, `int32 Floor`, `int32 Price`, `FSFDeliveryObjective UnlockObjective`, `TSoftClassPtr<AActor> ItemClass` |

## Gameplay Tags (`Config/DefaultGameplayTags.ini`)

- `Ore.Coal`, `Ore.Iron`
- `Item.Ingot.Iron`
- `Machine.WindStone`, `Machine.Campfire`, `Machine.Plate`
- `Upgrade.Pickaxe.Damage`, `Upgrade.Pickaxe.Shiny`, `Upgrade.Drill.Damage`, `Upgrade.Drill.Shiny`, `Upgrade.Throw.Power`, `Upgrade.Build.Grid`, `Upgrade.Build.Stabilization`, `Upgrade.Floor.2`

## Subsystems (`UGameInstanceSubsystem`)

| Subsystem | API | Squelette | Logique |
| --- | --- | --- | --- |
| `USFEconomySubsystem` | `GetMoney()`, `AddMoney(int64)`, `TrySpend(int64) -> bool`, `ComputeSellValue(const FSFOreInstance&) -> int64`, délégué `OnMoneyChanged(int64 NewMoney, int64 Delta)` | 01 | 04 |
| `USFProgressionSubsystem` | `RegisterDelivery(const FSFOreInstance&)`, `GetObjectiveProgress(FName ItemId)`, `IsItemUnlocked(FName ItemId)`, `GetUpgradeLevel(FGameplayTag)`, `SetUpgradeLevel(FGameplayTag, int32)`, délégués `OnItemUnlocked(FName)`, `OnUpgradeChanged(FGameplayTag, int32)` | 01 | 05 |
| `USFEventsSubsystem` | délégués `OnOreMined(FSFOreInstance, AActor* Deposit)`, `OnOreSold(FSFOreInstance, int64 Value)`, `OnElevatorStateChanged(ESFElevatorState)` | 01 | émis par 03 et 04, écoutés par 08 et 09 |
| `USFSaveSubsystem` | `SaveGame()`, `LoadGame()`, sauvegarde auto toutes les 15 min et à la fermeture | 01 | 01 |

`ComputeSellValue` reste paramétrable : prix de base × facteur de pureté × facteur de brillance, avec les facteurs dans une courbe ou une DataTable (`// TODO-DESIGN`).

## Enums

- `ESFElevatorState` : `Receiving`, `GoingUp`, `Selling`, `GoingDown`

## Collision (`Config/DefaultEngine.ini`, réglé par sf-01-core)

- Canaux objet : `SF_Grabbable`, `SF_Ore`
- Profils : `SF_Ore`, `SF_Grabbable`, `SF_ElevatorCatch` (volume de détection de l'ascenseur), `SF_BuildPreview`
