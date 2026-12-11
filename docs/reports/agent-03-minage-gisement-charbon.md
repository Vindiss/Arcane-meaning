# Rapport sf-03-minage : phase 1, gisement de charbon, géode et foreuse

Branche : `agent/03-minage/gisement-charbon`.

Compilation : `Result: Succeeded` (`scripts/Compiler.ps1`).

**Tests : 6 tests compilés, aucun exécuté** (lancement de l'éditeur interdit). Rien n'a été vérifié en jeu.

## Ce qui change

Tout est nouveau, dans `Public/Mining/` et `Private/Mining/`. Aucun asset créé ni modifié.

| Classe | Rôle | Fonctions principales |
| --- | --- | --- |
| `FSFDepositLayer`, `FSFDepositReserveConfig`, `FSFDepositReserve` (`SFMiningTypes.h`) | Couches `{quantité, pureté min, pureté max}`, mode de recharge, état de la réserve | `ConsumeUnit`, `Advance`, `GetCurrentLayerIndex`, `RollPurity` |
| `ASFDeposit` | Gisement : PV (`DT_Ores`), réserve, fissures, sauvegarde | `ApplyMiningDamage`, `AdvanceRecharge`, `GetHealth`, `GetRemainingUnits`, `IsDepleted` |
| `ASFGeode` | 1 géode = 1 unité, physique, profil `SF_Ore`, masse `DT_Ores` | `InitializeFromOre`, `Launch`, `GetOreInstance`, saisie et lâcher |
| `ASFDrill` | Foreuse : frappe le gisement sous elle toutes les `HitInterval` secondes | `PerformDrillHit`, `SetDrillActive`, valeurs par niveau d'amélioration |

**Règles appliquées**

- Une géode au plus par coup ; l'excès de dégâts est perdu.
- La pioche (tout auteur qui n'est pas une `ASFDrill`) consomme 1 unité par géode. La foreuse ne consomme rien.
- Réserve vide : la pioche n'inflige plus rien, la foreuse continue, à la pureté de la couche 1.
- Recharge par défaut : reformation d'un bloc 60 s après l'épuisement. L'autre mode (`Continuous`) rend une unité à la fois.
- Foreuse : pureté de la couche 1 par défaut ; `bFollowDepositLayer` suit la couche en cours.

**Events Blueprint**

- Gisement : `OnDepositHit`, `OnGeodeExtracted`, `OnDepositLayerChanged`, `OnDepositDepleted`, `OnDepositRespawned`.
- Géode : `OnGeodeGrabbed`, `OnGeodeReleased`, `OnGeodeVisualsUpdated`.
- Foreuse : `OnDrillMiningChanged`.

**Écarts**

- `DT_Ores` n'a pas été créée dans `Content/20_Systems/Mining/` : elle existe déjà dans `Content/00_core/Data/` et les réglages du projet pointent dessus.
- `BP_Deposit_V2` semble donner une géode tous les X PV, avec des couches liées aux PV restants (déduit des noms de variables). La classe suit le GDD : PV par géode, couches selon la réserve.

## Contrats utilisés

`ISFMineable`, `ISFGrabbable`, `ISFSellable`, `ISFSaveable`, `FSFOreInstance`, `FSFOreDefinition`, `FSFSaveRecord`,
`USFOreLibrary::GetOreDefinition`, `USFEventsSubsystem::BroadcastOreMined`, `USFProgressionSubsystem::GetUpgradeLevel`
(`Upgrade.Drill.Damage`, `Upgrade.Drill.Shiny`), `SFCollision::Profile_Ore`.

## À faire dans l'éditeur

**Ne pas reparenter les Blueprints existants.** Créer de nouveaux Blueprints dans `Content/20_Systems/Mining/` et y recopier les visuels :

- `BP_Deposit_V2` a des variables de même nom que le C++ (`EjectSpeed` au moins) et une autre logique d'extraction.
- `BP_Mineral_Base` dérive de `BP_ItemBase` : le reparenter ferait perdre la prise en main actuelle.
- La pioche et `BP_BasicQuarry` actuels passent par `ApplyDamage` : ils ne minent pas les nouveaux gisements.

Étapes :

1. **Tests.** Tools > Session Frontend > Automation, filtre `Spellforge.Mining`, lancer les 6 tests.
2. **Collision de la coque.** Ouvrir `SM_Geode_Shell` et vérifier qu'il a une collision simple. Sans elle, la géode ne tombe pas. S'il faut en ajouter une, c'est une modification d'asset existant.
3. **`BP_SFGeode`** (parent `SFGeode`) :
   - `ShellMesh` : mesh `SM_Geode_Shell`, matériau `M_GeodeShell` ;
   - `CoreMesh` : mesh `SM_GeodeCore_Coal`. Ne pas forcer de matériau sur le composant (il resterait sur le fer) ;
   - `ShinyEffect` : choisir un système Niagara.
4. **Vérifier la pureté.** Poser des `BP_SFGeode` avec `OreInstance` = `Ore.Coal`, pureté 0, 5 et 10. La coque doit être entière, à moitié retirée, puis absente. Sinon, régler `PurityParameterScale` (0.1 aujourd'hui, 1.0 si le matériau attend 0 à 10).
5. **`DT_Ores`.** Renseigner `CoreMesh` pour `Ore.Coal` et `Ore.Iron`. Vérifier PV 100 / 1000 et masse 0.5. La ligne `Item.Ingot.Iron` semble absente : à vérifier avant la phase 3.
6. **`BP_SFDeposit_Coal`** (parent `SFDeposit`) :
   - `Mesh` : `SM_CoalDeposit_01`, avec collision ;
   - `GeodeClass` : `BP_SFGeode` (sans cela les géodes sont invisibles et sans physique) ;
   - déplacer `GeodeSpawnPoint` : la flèche donne le sens d'éjection ;
   - facultatif : dans `OnDepositLayerChanged`, afficher le mesh de la couche (`SM_CoalDeposit_01`, `_02_Mid`, `_03_Core`).
7. **Fissures.** Créer un nouveau matériau avec un paramètre scalaire `CrackAmount` (0 à 1) et l'appliquer au mesh du gisement.
8. **`BP_SFDrill`** (parent `SFDrill`) : `Mesh` = `SM_Quarry_Drill`, placer `EjectPoint`, ajuster `DetectionDistance` à la hauteur du modèle.
9. **Niveau.** Placer un `BP_SFDeposit_Coal` et un `BP_SFDrill` au-dessus d'un second gisement.

## Comment tester en jeu

La pioche du joueur n'appelle pas encore `ISFMineable` (sf-02). En attendant :

1. **Pioche simulée.** Dans le Level Blueprint, sur une touche : `Apply Mining Damage` sur le gisement, `Damage` = 25, `Shiny Chance` = 0.5, `Source` = le pawn.
   - Au 4e appui, une géode sort.
   - Après 15 géodes, plus rien ne sort. 60 s plus tard, le gisement se reforme.
2. **Puretés.** Les 6 premières géodes vont de 1 à 3, les 6 suivantes de 3 à 6, les 3 dernières de 6 à 9.
3. **Foreuse.** Elle sort une géode toutes les 5 s (20 dégâts par seconde, 100 PV), sans fin, de pureté 1 à 3.
4. **Amélioration.** `Set Upgrade Level` (`Upgrade.Drill.Damage`, 2) : une géode toutes les 2,5 s environ (45 par seconde, arrondi au coup suivant).
5. **Sauvegarde.** Miner 4 géodes, arrêter le PIE, relancer : il reste 11 unités.

La saisie des géodes à la main ne peut pas être testée avant sf-02.

## Demandes

- **sf-02 (joueur)** :
  - la pioche appelle `ISFMineable::Execute_ApplyMiningDamage` sur l'acteur touché, avec le pawn en `Source` ;
  - valeurs proposées par sf-10 : dégâts 25 / 50 / 100 / 200, brillance 5 / 10 / 15 % ;
  - saisie via `ISFGrabbable`. La géode applique elle-même la vitesse de `OnGrabReleased` : ne pas ajouter une seconde impulsion.
- **sf-06 (construction)** :
  - l'extracteur constructible doit utiliser `ASFDrill`. Comme `BP_BasicQuarry` dérive d'objets de construction, il faudrait l'y attacher en Child Actor. Si ce n'est pas praticable, demander à sf-03 de transformer le forage en composant ;
  - appeler `SetDrillActive(false)` sur l'aperçu de construction ;
  - la sauvegarde des foreuses posées relève de son gestionnaire.
- **sf-01 (contrats)** :
  - seul le type `ASFDrill` distingue le minage automatique. Si un autre système doit miner sans consommer la réserve, il faudra un contrat ;
  - aucun contrat ne permet de chauffer une géode (feu de camp, phase 3).
- **sf-04 (ascenseur)** : les géodes sont des `ISFSellable` au profil `SF_Ore` ; les détruire après la vente.

**Non couvert** : fer et gisement de fer (phase 3 : couches 4 / 4 / 2 et 90 s proposés par sf-10), fonte, géodes fragiles,
sauvegarde des géodes posées au sol (elles disparaissent au rechargement).

## TODO-DESIGN

| Valeur | Où | Provisoire |
| --- | --- | --- |
| Mode de recharge (le GDD §7.2 dit « au fil du temps ») | `ReserveConfig.RechargeMode` | Reformation d'un bloc |
| Délai de reformation / intervalle de recharge continue | `ReserveConfig.ReformationDelay`, `RegenInterval` | 60 s / 20 s |
| Couches du charbon | `ReserveConfig.Layers` | 6 × (1-3), 6 × (3-6), 3 × (6-9) |
| Pureté de la foreuse | `ASFDrill::bFollowDepositLayer` | faux (couche 1) |
| Dégâts par seconde de la foreuse | `DamagePerSecondByLevel` | 20 / 30 / 45 |
| Brillance de la foreuse | `ShinyChanceByLevel` | 5 / 10 / 15 % |
| Intervalle entre deux coups | `HitInterval` | 0,5 s |
| Vitesse d'éjection des géodes | `EjectSpeed` (gisement et foreuse) | 300 cm/s |
| PV de secours hors `DT_Ores` | `FallbackMaxHealth` | 100 |
