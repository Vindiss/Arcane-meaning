# Rapport — agent/10-equilibrage/valeurs-demo

## Ce qui change
Propositions d'équilibrage dans `docs/balancing/` : `propositions-demo.md`, `SellValue.csv`, `DT_Ores.csv`,
`DT_ShopItems.csv`. Aucun code ni asset modifié. **Les valeurs chiffrées sont « À valider par l'équipe ».**

Orientations reçues le 11/12/2026 et intégrées : boutique moins chère (prix ensuite multipliés par 3),
gisements reformés en entier, une géode compte pour plusieurs objectifs, objectifs de livraison à la place
des paliers « pièces totales ».

**Écart ouvert :** avec ces prix, les jalons du GDD §4.2 ne sont pas tenus (extracteur ~15 min, étage 2 ~54 min).

## Contrats utilisés
`FSFOreDefinition`, `FSFShopItemRow`, `FSFDeliveryObjective`, tags de `docs/contracts.md`.

## À faire dans l'éditeur (après validation, et une fois la phase 0 compilée)
1. Importer `DT_Ores.csv` en DataTable avec la ligne `SFOreDefinition`.
2. Importer `DT_ShopItems.csv` en DataTable avec la ligne `SFShopItemRow`, puis renseigner `ItemClass`.
3. Importer `SellValue.csv` en **CurveTable**, interpolation linéaire.
4. Renseigner `CoreMesh` ; les `CoreColor` sont des couleurs de remplacement.

## Comment tester en jeu
Les imports n'ont pas été essayés (les structs C++ n'existent pas encore). Une fois la boucle jouable,
chronométrer : premier extracteur, accès à l'étage 2, géodes livrées par minute.

## Demandes
- **sf-00** : reporter les orientations dans `CLAUDE.md` (section 2) et mettre à jour la consigne de sf-03,
  qui mentionne encore une réserve qui « se régénère avec le temps ».
- **sf-03** : pas de régénération unité par unité ; reformation complète après épuisement ; extracteur à la
  pureté de la couche 1 (interprétation à confirmer, §4 des propositions).
- **sf-01** : fixer la correspondance tag → ligne de `DT_Ores` (proposé : nom de ligne = tag).
- **sf-01 / sf-05** : `FSFShopItemRow` ne permet pas d'exprimer « le prix double à chaque extracteur » (§10.5).
  Proposé : un champ `PriceMultiplier` (2 pour l'extracteur, 1 ailleurs). Il ne porte pas non plus l'effet d'une
  amélioration : les valeurs par niveau restent à exposer en UPROPERTY.
- **sf-04** : lire `PurityFactor` et `ShinyFactor` dans une CurveTable.
- **sf-05** : une géode compte pour tous les objectifs compatibles, mais une seule fois chacun.
- **sf-07** : nombre de gisements supposé : 4 (charbon), 3 (fer).

## TODO-DESIGN
Toutes les valeurs de `docs/balancing/`.
