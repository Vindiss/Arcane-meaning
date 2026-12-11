# Rapport sf-03-minage : phase 1, gisement de charbon, géode et foreuse

Branche : `agent/03-minage/gisement-charbon`.

Compilation : `Result: Succeeded` (`scripts/Compiler.ps1`, puis une passe avec `-DisableUnity`).

**Tests : 7 tests compilés, aucun exécuté** (lancement de l'éditeur interdit). Rien n'a été vérifié en jeu.

> **Avant de tester : passer `DepositHP` de `Ore.Coal` de 100 à 1500 dans `DT_Ores`.**
> `DepositHP` est désormais le total de PV du gisement, et une géode coûte 100 PV. Avec 100, un gisement ne donne
> qu'une seule géode avant 60 s d'attente.

## Écart avec le GDD §7.2 (refonte suite à la revue QA, R1)

Décision de l'équipe : **la réserve est supprimée.**

| GDD §7.2 (et fiche sf-03) | Implémenté |
| --- | --- |
| Les PV remontent au maximum après chaque minerai | Les PV du gisement ne remontent qu'à la reformation ; une géode sort tous les `HPPerGeode` PV perdus |
| Réserve de minerais, consommée par la pioche, régénérée au fil du temps | Aucune réserve ni unité |
| La foreuse ne consomme pas la réserve et fore sans fin | Pioche et foreuse entament le même compteur ; la foreuse épuise aussi le gisement et attend la reformation |

## Ce qui change

Tout est dans `Public/Mining/` et `Private/Mining/`. Aucun asset créé ni modifié.

| Classe | Rôle | Fonctions principales |
| --- | --- | --- |
| `FSFDepositLayer` (`SFMiningTypes.h`) | Couche : seuil de PV restants et plage de pureté | `FindIndexForHealthRatio`, `RollPurity` |
| `ASFDeposit` | Gisement : PV (`DT_Ores`), géodes par seuil, épuisement, reformation, fissures, sauvegarde | `ApplyMiningDamage`, `AdvanceReformation`, `GetHealth`, `IsDepleted`, `GetCurrentLayerIndex` |
| `ASFGeode` | 1 géode = 1 unité, physique, profil `SF_Ore`, masse `DT_Ores` | `InitializeFromOre`, `Launch`, `GetOreInstance`, saisie et lâcher |
| `ASFDrill` | Foreuse : frappe le gisement sous elle toutes les `HitInterval` secondes | `PerformDrillHit`, `SetDrillActive`, valeurs par niveau d'amélioration |

**Règles appliquées**

- Pioche et foreuse ajoutent leurs dégâts au même compteur `DamageTaken`.
- Une géode sort tous les `HPPerGeode` PV perdus. L'excès compte pour la suivante : un gros coup en lâche plusieurs.
  Ce qui dépasse les PV restants du gisement est perdu.
- La pureté est celle de la couche de la **tranche de PV** qui a donné la géode (PV restants au début de la tranche),
  quel que soit l'outil. Avec 1500 PV et 100 PV par géode : 5 géodes par couche.
- La chance de brillance et le point de sortie sont ceux de l'outil dont le coup a franchi le seuil.
- Si les PV du gisement ne sont pas un multiple de `HPPerGeode`, le reliquat ne donne pas de géode.
- À 0 PV : épuisé, aucun dégât pris, reformation complète après 60 s. La foreuse reste posée, s'arrête
  (`IsMining` faux) puis reprend.
- Sauvegarde : `DamageTaken`, état épuisé et minuteur de reformation.

**Events Blueprint**

- Gisement : `OnDepositHit`, `OnGeodeExtracted` (une fois par géode), `OnDepositLayerChanged`, `OnDepositDepleted`,
  `OnDepositRespawned`.
- Géode : `OnGeodeGrabbed`, `OnGeodeReleased`, `OnGeodeVisualsUpdated`.
- Foreuse : `OnDrillMiningChanged`.

**Revue QA**

- **R1** : tranchée par la refonte.
- **m2** (DPS réel inférieur au réglage) : l'excès de dégâts est reporté, la perte n'a plus lieu qu'au dernier coup
  d'un gisement. Couvert par le test `Deposit.DamageCarryOver`.
- **m3** : rapport corrigé (ligne `Item.Ingot.Iron` et vérification de sauvegarde).
- **m1** (les tests ne déclenchent pas `BeginPlay`) : inchangé. Le minuteur de la foreuse, le `Tick` de reformation,
  `BroadcastOreMined` et les améliorations restent à vérifier en jeu.

**Autres écarts**

- `DT_Ores` n'a pas été créée dans `Content/20_Systems/Mining/` : elle existe dans `Content/00_core/Data/`.
- `AActor` possède déjà un membre `Layers` : la propriété s'appelle `DepositLayers`.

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

1. **Tests.** Tools > Session Frontend > Automation, filtre `Spellforge.Mining`, lancer les 7 tests.
2. **Collision de la coque.** Ouvrir `SM_Geode_Shell` et vérifier qu'il a une collision simple. Sans elle, la géode ne tombe pas. S'il faut en ajouter une, c'est une modification d'asset existant.
3. **`BP_SFGeode`** (parent `SFGeode`) :
   - `ShellMesh` : mesh `SM_Geode_Shell`, matériau `M_GeodeShell` ;
   - `CoreMesh` : mesh `SM_GeodeCore_Coal`. Ne pas forcer de matériau sur le composant (il resterait sur le fer) ;
   - `ShinyEffect` : choisir un système Niagara.
4. **Vérifier la pureté.** Poser des `BP_SFGeode` avec `OreInstance` = `Ore.Coal`, pureté 0, 5 et 10. La coque doit être entière, à moitié retirée, puis absente. Sinon, régler `PurityParameterScale` (0.1 aujourd'hui, 1.0 si le matériau attend 0 à 10).
5. **`DT_Ores`.** Renseigner `CoreMesh` pour `Ore.Coal` et `Ore.Iron`, masse 0.5. **Passer `DepositHP` à 1500 pour
   `Ore.Coal`** (15 géodes) et, pour la phase 3, à 10000 pour `Ore.Iron` (10 géodes à 1000 PV).
6. **`BP_SFDeposit_Coal`** (parent `SFDeposit`) :
   - `Mesh` : `SM_CoalDeposit_01`, avec collision ;
   - `GeodeClass` : `BP_SFGeode` (sans cela les géodes sont invisibles et sans physique) ;
   - déplacer `GeodeSpawnPoint` : la flèche donne le sens d'éjection ;
   - gisement de la cave (facultatif) : `HPPerGeode` = 500 (3 géodes) et `ReformationDelay` = 0 (jamais) ;
   - facultatif : dans `OnDepositLayerChanged`, afficher le mesh de la couche (`SM_CoalDeposit_01`, `_02_Mid`, `_03_Core`).
7. **Fissures.** Créer un nouveau matériau avec un paramètre scalaire `CrackAmount` (0 à 1) et l'appliquer au mesh du gisement.
8. **`BP_SFDrill`** (parent `SFDrill`) : `Mesh` = `SM_Quarry_Drill`, placer `EjectPoint`, ajuster `DetectionDistance` à la hauteur du modèle.
9. **Niveau.** Placer un `BP_SFDeposit_Coal` et un `BP_SFDrill` au-dessus d'un second gisement.

## Comment tester en jeu

Prérequis : `DepositHP` du charbon à 1500. La pioche du joueur n'appelle pas encore `ISFMineable` (sf-02).

1. **Pioche simulée.** Dans le Level Blueprint, sur une touche : `Apply Mining Damage` sur le gisement, `Damage` = 25,
   `Shiny Chance` = 0.5, `Source` = le pawn.
   - Une géode sort tous les 4 appuis.
   - Après 60 appuis (15 géodes), plus rien ne sort. 60 s plus tard, le gisement se reforme.
2. **Puretés.** Les 5 premières géodes vont de 1 à 3, les 5 suivantes de 3 à 6, les 5 dernières de 6 à 9.
3. **Gros coup.** Sur un gisement neuf, `Damage` = 350 : 3 géodes. L'appui suivant à `Damage` = 50 en donne une 4e.
4. **Foreuse.** Une géode toutes les 5 s (20 dégâts par seconde), 15 géodes, 60 s d'arrêt, puis elle reprend.
5. **Ensemble.** Frapper le gisement foré : les géodes sortent au gisement ou à la foreuse selon qui franchit le seuil.
6. **Amélioration.** `Set Upgrade Level` (`Upgrade.Drill.Damage`, 2) : 45 dégâts par seconde, une géode toutes les 2,2 s.
7. **Sauvegarde.** Miner 4 géodes, arrêter puis relancer le PIE. Afficher `GetHealth` avec un `Print String` : 1100.
   Refaire le test sur un gisement épuisé : le minuteur reprend où il en était.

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
- **sf-01 (contrats)** : aucun contrat ne permet de chauffer une géode (feu de camp, phase 3).
- **sf-00 (orchestrateur)** : noter la suppression de la réserve dans `CLAUDE.md` §2 et mettre à jour la fiche
  `sf-03-minage`, qui la décrit encore.
- **sf-10 (équilibrage)** : revoir §4 et `DT_Ores.csv` (`DepositHP` = total de PV du gisement) ; la foreuse ne fore
  plus sans fin, ce qui réduit son rendement.
- **sf-04 (ascenseur)** : les géodes sont des `ISFSellable` au profil `SF_Ore` ; les détruire après la vente.

**Non couvert** : fer et gisement de fer (phase 3 : `HPPerGeode` = 1000 et reformation en 90 s proposés), fonte, géodes fragiles,
sauvegarde des géodes posées au sol (elles disparaissent au rechargement).

## TODO-DESIGN

| Valeur | Où | Provisoire |
| --- | --- | --- |
| PV totaux d'un gisement de charbon | `DT_Ores.DepositHP` | 1500 proposé (100 aujourd'hui) |
| PV par géode | `ASFDeposit::HPPerGeode` | 100 |
| Seuils des couches (PV restants) | `ASFDeposit::DepositLayers` | 67 % / 34 % / 0 % |
| Puretés des couches | `ASFDeposit::DepositLayers` | 1-3, 3-6, 6-9 |
| Délai de reformation | `ASFDeposit::ReformationDelay` | 60 s |
| Dégâts par seconde de la foreuse | `DamagePerSecondByLevel` | 20 / 30 / 45 |
| Brillance de la foreuse | `ShinyChanceByLevel` | 5 / 10 / 15 % |
| Intervalle entre deux coups | `HitInterval` | 0,5 s |
| Vitesse d'éjection des géodes | `EjectSpeed` (gisement et foreuse) | 300 cm/s |
| PV de secours hors `DT_Ores` | `FallbackMaxHealth` | 1500 |
