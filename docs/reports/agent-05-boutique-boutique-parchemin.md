# sf-05 — Boutique et progression (étages 1 et 2)

Branche : `agent/05-boutique/boutique-parchemin`.

**État :** compilation réussie. Les tests sont compilés mais **n'ont pas été exécutés** (ils demandent l'éditeur), et rien n'a été essayé en jeu.

## Ce qui change

| Classe | Rôle |
| --- | --- |
| `USFShopLibrary` | État d'une offre (`GetOfferState`) et lecture d'une ligne (`GetShopRow`) |
| `ASFShopScroll` | Point d'entrée du parchemin : `OpenShop`, event `OnShopOpened(Opener, bFirstTime)`. Aucun composant |
| `ASFShopItem` | Article physique saisissable, consommé à l'achat |
| `ASFShopDisplay` | Présentoir d'un article : texte (nom, prix, progression), apparition et rappel de l'article |
| `ASFShopZone` | Base des zones : boîte examinée toutes les 0,2 s |
| `ASFPurchaseZone` | `TryPurchase` : paiement, amélioration ou apparition de `ItemClass`, refus affiché en rouge |
| `ASFDeliveryZone` | `TryDeliver` : compte les minerais lâchés, sans les consommer, une seule fois chacun |

Règles :
- Une amélioration s'achète une fois, et le niveau N demande le niveau N-1.
- Un article avec `ItemClass` et sans tag est rachetable.
- Une ligne sans tag ni `ItemClass` (ou un tag avec niveau 0) est « Indisponible » et n'est jamais débitée.
- Un article ou un minerai lancé à travers une zone est pris en compte s'il y est au moment de l'examen.

Écart avec le plan : `ASFShopScroll` n'est pas `ISFSaveable`. La porte n'est pas sauvegardée, donc mémoriser
« déjà ouvert » aurait empêché de la rouvrir après un rechargement.

## Contrats utilisés

`ISFInteractable`, `ISFGrabbable`, `ISFSellable`, `FSFShopItemRow`, `FSFDeliveryObjective`, `USFProgressionSubsystem`,
`USFEconomySubsystem`, `USFOreLibrary`, `SFCollision`.

`Core/` n'est pas modifié : la logique et la sauvegarde de `USFProgressionSubsystem` existaient déjà.

## À faire dans l'éditeur

### 1. `DT_ShopItems` (`Content/00_core/Data`)

Je ne l'ai pas modifié (asset existant). **Ne pas réimporter `docs/balancing/DT_ShopItems.csv`** : il n'a pas les
colonnes d'amélioration et effacerait la saisie.

1. `Machine.Drill` : `ItemClass` = `BP_SFDrill`, `PricePerPurchaseMultiplier` = **2.0**.
2. `Machine.Plate.1x1` : `ItemClass` = `BP_Plate1x1`.
3. `WindStone`, `Campfire`, `Plate.2x2`, `Plate.3x3` : laisser vides (classes sf-06). `Debt` : ne rien faire.
4. Remplir les améliorations :

| Ligne(s) | `GrantedUpgradeTag` | `GrantedUpgradeLevel` |
| --- | --- | --- |
| `Upgrade.Pickaxe.Damage.1` / `.2` / `.3` | `Upgrade.Pickaxe.Damage` | 1 / 2 / 3 |
| `Upgrade.Pickaxe.Shiny.1` / `.2` | `Upgrade.Pickaxe.Shiny` | 1 / 2 |
| `Upgrade.Drill.Damage.1` / `.2` | `Upgrade.Drill.Damage` | 1 / 2 |
| `Upgrade.Drill.Shiny.1` / `.2` | `Upgrade.Drill.Shiny` | 1 / 2 |
| `Upgrade.Throw.Power.1` / `.2` | `Upgrade.Throw.Power` | 1 / 2 |
| `Upgrade.Build.Grid` | `Upgrade.Build.Grid` | 1 |
| `Upgrade.Build.Stabilization` | `Upgrade.Build.Stabilization` | 1 |

### 2. Parchemin `BP_MagicShop`

1. Class Settings > Parent Class : `SFShopScroll`.
2. Dans l'Event Graph, retirer la détection de touche (`WasInputKeyJustPressed`, `EnableInput` / `DisableInput`).
3. Ajouter l'event **On Shop Opened**, avec un nœud Comment. Y relier l'animation d'ouverture ; si `bFirstTime`, appeler le
   dispatcher `OnFirstInteract` (que `BP_PorteRunes` écoute déjà).
4. Vérifier qu'un composant du parchemin ou du pupitre **bloque le canal Visibility**, sinon le joueur ne peut pas le viser.
5. Sur chaque instance placée, régler `FloorNumber` (informatif).

### 3. Niveau (hub de l'étage 1)

1. Placer une `SFDeliveryZone` et une `SFPurchaseZone`, bien séparées. La boîte se redimensionne sur le composant `Volume`.
2. Devant la zone d'achat, laisser de la place à la flèche `DeliveryPoint` (l'objet acheté y apparaît).
3. Placer une `SFShopDisplay` par article ; dans `ArticleRow`, choisir `DT_ShopItems` et la ligne.
   Ligne `Upgrade.Floor.2` comprise. Optionnel : `ItemDisplayMesh`.
4. Garder les présentoirs à moins de 30 m de la zone d'achat (`MaxItemDistance`), sinon l'article lâché est rappelé.
5. Le texte fait face à l'axe X de l'acteur : orienter les acteurs vers le joueur.

### 4. Arrêt de l'étage 2 (quand l'étage 2 sera construit)

Mettre **`UnlockTag` = `Upgrade.Floor.2`** sur son `SFElevatorStop`. Sans ce tag, l'arrêt est ouvert d'office.

## Comment tester

Automatisation : Session Frontend > Automation > `Spellforge.Shop` (`Delivery`, `Purchase`, `Scroll`,
`Repeatable`, `PreviousLevel`, `UnavailableRow`). Le paramètre `bFirstTime` du parchemin n'est pas vérifié par les tests
(il n'est visible que du Blueprint).

En jeu, après les étapes ci-dessus (pour repartir de zéro, supprimer `Saved/SaveGames/SpellForge_Save.sav`) :
1. Présentoir `Upgrade.Pickaxe.Damage.1` : il affiche « Livrer Charbon : 0/8 ».
2. Lâcher des géodes de charbon dans la zone de livraison : le compteur monte, les géodes restent.
3. Reprendre et reposer une géode : le compteur ne bouge pas.
4. À 8, un article apparaît. Le poser dans la zone d'achat sans 36 pièces : message rouge, rien n'est débité.
5. Vendre par l'ascenseur, reprendre l'article et le reposer : « Acheté », l'argent baisse, la pioche frappe plus fort.
6. Étage 2 : même parcours (30 charbons de pureté ≥ 5, puis 1 125 pièces). Pour aller vite, baisser temporairement
   la quantité et le prix dans la table, puis les remettre.
7. Quitter et relancer : compteurs, achats et améliorations sont conservés.

## Demandes

- **sf-03** : sauvegarder la foreuse achetée. `SFDrill` n'est ni `ISFSaveable` ni `ISFGrabbable` : elle disparaît au
  rechargement, alors que l'achat reste compté, et ne peut pas être portée.
- **sf-06** : sauvegarder ses machines achetées (même conséquence) ;
  fournir les classes de WindStone, Campfire, Plate 2x2 et 3x3.
- **sf-06** : les machines achetées doivent être déplaçables. `BP_Plate1x1` utilise l'ancienne interface `BPI_Grab`, que
  `SFCharacter` n'appelle pas : elle apparaîtra au point de livraison mais ne pourra probablement pas être portée.
- **sf-03** : si les géodes deviennent persistantes, sauvegarder aussi le tag d'acteur `SF.Delivered`.
- **sf-10** : reporter les tags et le multiplicateur 2.0 dans `DT_ShopItems.csv`.

## TODO-DESIGN

- `ASFShopDisplay::MaxItemDistance` : 3 000 cm.
- `ASFPurchaseZone::MessageDuration` : 3 s.
- `Machine.Drill` : `PricePerPurchaseMultiplier` 2.0.
- Prix et objectifs de `DT_ShopItems`.
