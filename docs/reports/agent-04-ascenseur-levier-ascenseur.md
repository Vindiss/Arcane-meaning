# Rapport sf-04-ascenseur : ascenseur et leviers

Branche : `agent/04-ascenseur/levier-ascenseur`.

Compilation : `Result: Succeeded` (`scripts/Compiler.ps1`).

**Tests : 3 tests compilés, aucun exécuté** (lancement de l'éditeur interdit). À lancer avant la fusion.

## Ce qui change

Un **seul ascenseur** est partagé par tous les étages (décision de l'équipe pendant cette tâche).

| Classe | Rôle |
| --- | --- |
| `ASFElevatorStop` | Point d'arrêt placé dans le niveau : `FloorNumber`, `UnlockTag`, `bIsSurface` (point de vente) |
| `ASFElevator` | Louche + volume `SF_ElevatorCatch`, cycle `ESFElevatorState`, appels, vente |
| `ASFElevatorLever` | Un par étage, `ISFInteractable`, va-et-vient du manche puis action |
| `ESFElevatorLeverAction` | Ce que produit un levier : départ, appel, appel mémorisé, en approche, déjà appelé, indisponible |

Fonctions principales : `ASFElevator::UseLever`, `GetLeverAction`, `AdvanceElevator`, `InitializeElevator`.

Règles :
- L'ascenseur démarre à l'étage débloqué le plus profond (numéro le plus élevé).
- Levier de l'étage où il attend : départ vers la surface. Levier d'un autre étage : appel, sans vente.
- Un appel fait pendant un trajet est mémorisé (dans l'ordre, sans doublon).
- À la surface, tout `ISFSellable` encore dans le volume est crédité puis détruit. Les autres objets redescendent.
- Après la vente : premier appel en attente, sinon étage débloqué le plus profond.
- Le levier joue toujours son va-et-vient ; son texte d'interaction explique ce qui va se passer.
- Les minerais ne sont ni attachés ni figés : ils peuvent tomber pendant le trajet.

**Économie** : aucun code. `ComputeSellValue` du socle (DT_Ores × courbe de pureté × brillance) répond au besoin.
La dette n'est pas dans cette tâche (décision : achat dans la boutique, sf-05 en phase 2).

## Contrats utilisés

`ISFInteractable` (implémenté), `ISFSellable`, `FSFOreInstance`, `ESFElevatorState`,
`USFEconomySubsystem` (`ComputeSellValue`, `AddMoney`), `USFEventsSubsystem`
(`BroadcastElevatorStateChanged`, `BroadcastOreSold`), `USFProgressionSubsystem` (`GetUpgradeLevel`),
profil `SF_ElevatorCatch`, canaux `SF_Ore` et `SF_Grabbable`.

Le contrat ne transporte pas l'étage : `ASFElevator` a son propre délégué
`OnElevatorStateChanged(NewState, CurrentFloor, TargetFloor)` (surface = -1), en plus de la diffusion par `USFEventsSubsystem`.

**À savoir pour les écouteurs** : `GoingUp` et `GoingDown` servent aussi aux trajets d'appel entre étages.
`GoingUp` n'est donc pas toujours suivi de `Selling`.

## À faire dans l'éditeur

1. **Lancer les tests.** Tools > Session Frontend > Automation, filtre `Spellforge.Elevator` (3 tests), puis `Spellforge.Core`.
2. **Créer `BP_SFElevator`** dans `Content/20_Systems/Elevator/`, classe parente `SFElevator`.
   - `ScoopMesh` : mesh de la louche (en attendant, `SM_Minecart_Body`). Ajouter les chaînes en composants.
   - La collision doit être **creuse**. Si le mesh n'a qu'une boîte de collision, le dupliquer dans `Elevator/` et régler la
     copie (plusieurs boîtes, ou « Use Complex Collision As Simple »). Ne pas modifier le mesh existant.
   - Garder un preset qui bloque `SF_Ore` (`BlockAllDynamic`).
   - `CatchVolume` : l'ajuster à l'intérieur de la louche, sans dépasser du bord.
   - Sons : sur `OnElevatorStateChanged` (`move_asc`) et `OnOreSold` (`money`), avec un nœud Comment sur chaque Event.
3. **Créer `BP_SFElevatorLever`** (même dossier, parente `SFElevatorLever`).
   - Régler `BaseMesh` et `HandleMesh`, placer `HandlePivot` à la base du manche (rotation en pitch).
   - Facultatif : son sur `OnLeverPulled`, avec un nœud Comment.
4. **Préparer le niveau** (la carte qui contient les deux étages).
   - Retirer `BP_Ascenseur`.
   - Placer trois `SFElevatorStop`, **alignés verticalement** : étage 1 (`FloorNumber` 1, sans tag), étage 2
     (`FloorNumber` 2, `UnlockTag` = `Upgrade.Floor.2`), surface (`bIsSurface`). La position de l'arrêt est celle de
     l'origine de l'ascenseur.
   - Placer un `BP_SFElevator` (il se positionne seul au démarrage).
   - Placer un levier par étage, au sol à côté de l'ascenseur (pas dessus), et renseigner son `Stop`. `Elevator` peut rester vide.
   - Vérifier que la louche passe librement à travers le puits, et qu'**aucun volume de destruction du gouffre ne coupe
     son trajet**.
5. **Créer la courbe de pureté** `C_PurityMultiplier` (CurveFloat) dans `Content/20_Systems/Elevator/`.
   Valeurs proposées par sf-10 (`SellValue.csv`), à valider : pureté 0 à 10 → 1, 1, 1, 2, 2, 2, 3, 3, 4, 4, 5.
   La renseigner dans Project Settings > Game > SpellForge > `PurityMultiplierCurve` et committer `Config/DefaultGame.ini`.
6. **Vérifier `DT_ShopItems`** : la ligne `Upgrade.Floor.2` doit avoir `GrantedUpgradeTag` = `Upgrade.Floor.2` et
   `GrantedUpgradeLevel` = 1. Sinon l'achat ne débloque pas l'arrêt.

## Comment tester en jeu

Sans les géodes de sf-03 : créer un Blueprint de test avec une sphère (preset `SF_Ore`, Simulate Physics) qui implémente
l'interface `SFSellable` et renvoie `Ore.Coal`. Sans le joueur de sf-02 : appeler `Interact` sur un levier depuis une touche
du Level Blueprint.

1. Poser deux géodes dans la louche, actionner le levier de l'étage : le manche fait un aller-retour, puis la louche monte (10 s).
2. Pousser une géode hors de la louche pendant la montée. En haut, `GetMoney` n'augmente que pour l'autre.
3. La louche redescend (10 s). Une pièce de construction ou un objet non vendable laissé dedans est toujours là.
4. Appeler `SetUpgradeLevel(Upgrade.Floor.2, 1)`, puis actionner le levier de l'étage 2 : la louche y descend, sans vente.
5. Pendant un trajet, actionner le levier de l'autre étage : la louche y va 3 s après la fin du trajet (ou juste après la vente).
6. Surveiller les géodes au départ et à l'arrivée : elles ne doivent ni traverser la louche ni sauter. En cas de problème,
   revoir la collision, activer le CCD sur les géodes ou baisser `TravelEaseExponent`.

## Demandes

- **sf-01** : ajouter l'étage au contrat de l'ascenseur, par exemple un délégué supplémentaire
  `(ESFElevatorState, int32 CurrentFloor, int32 TargetFloor)` dans `USFEventsSubsystem` (compatibilité ascendante).
- **sf-05** : remboursement de la dette (GDD §10.3, achat à 1 000 000 000 dans la boutique, phase 2), qui devra signaler
  la victoire. Faire accorder `Upgrade.Floor.2` au niveau 1 par l'article d'accès à l'étage 2.
- **sf-07** : `Bottomless_hole` ne semble détruire que les `BP_Mineral_Base` (noms relevés dans le fichier binaire, à
  confirmer dans l'éditeur). Les nouvelles géodes C++ doivent aussi être détruites dans le gouffre, **sous** l'étage le plus
  profond pour ne pas vider la louche en route. Prévoir aussi un puits assez large entre les étages.
- **sf-03 / sf-06** : géodes et lingots au preset `SF_Ore`, avec `ISFSellable`.
- **Équipe** : le joueur peut-il monter dans la louche jusqu'à la surface ? Rien ne l'en empêche aujourd'hui, et le GDD
  ne le dit pas.

## TODO-DESIGN

| Valeur | Où | Provisoire |
| --- | --- | --- |
| Durée d'un appel entre étages | `ASFElevator::CallTravelDuration` | 10 s |
| Temps en haut après la vente | `ASFElevator::SellingDuration` | 1 s |
| Pause avant un appel mémorisé | `ASFElevator::QueuedCallPauseDuration` | 3 s |
| Angle et durée du levier | `ASFElevatorLever::SwingAngle`, `SwingDuration` | 45°, 0,6 s |
| Dimensions du volume de détection | `ASFElevator::CatchVolume` | 300 × 300 × 150 cm |
| Courbe de pureté | `C_PurityMultiplier` (à créer) | aucune, donc facteur 1.0 |

La sauvegarde ne conserve pas la position de l'ascenseur : au chargement il repart de l'étage débloqué le plus profond.
