# Équilibrage de la démo (étages 1 et 2) — propositions

**Statut : les valeurs chiffrées de ce document et des CSV sont « À valider par l'équipe ».**
Les temps et revenus sont des **estimations calculées à la main**, sans aucun test en jeu.

> **Alerte : avec les prix actuels, les jalons du GDD §4.2 ne sont plus tenus.**
> Premier extracteur vers **15 min** (visé 5 à 10), étage 2 vers **54 min** (visé ~20). Voir §3.

## 0. Orientations reçues le 11/12/2026

1. Compenser la suppression du combo par **une boutique moins chère**.
2. Les gisements **se reforment en entier** ; la pureté reste basse (voir l'interprétation au §4).
3. Une géode peut compter pour **plusieurs objectifs**.
4. Les objectifs de livraison **remplacent** les paliers « pièces totales » du §10.5.
5. Prix de boutique **au moins 3 fois plus élevés** que la première version « moins chère » (× 3 appliqué).

Les prix de base des minerais (charbon 1, fer 15) sont conservés.

## 1. Formule de vente — À valider par l'équipe

`Valeur = BasePrice × PurityFactor(pureté) × (ShinyFactor si brillant, sinon 1)`

| Pureté | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `PurityFactor` (= charbon) | 1 | 1 | 1 | 2 | 2 | 2 | 3 | 3 | 4 | 4 | 5 |
| Fer | 15 | 15 | 15 | 30 | 30 | 30 | 45 | 45 | 60 | 60 | 75 |
| Lingot de fer | 30 | 30 | 30 | 60 | 60 | 60 | 90 | 90 | 120 | 120 | 150 |

- `ShinyFactor = 2` (GDD §7.4), cumulé avec la pureté.
- Les paliers entiers évitent les arrondis. Un charbon vaut 1 à 5 pièces : le prix du GDD est le plancher.
- **Lingot :** `BasePrice` 30, soit 2 × le minerai. Il garde la pureté et la brillance d'origine.
- `SellValue.csv` est au format **CurveTable** (colonnes = pureté, interpolation linéaire).

## 2. Hypothèses du modèle — à mesurer en test

| Paramètre | Valeur proposée ou supposée |
| --- | --- |
| Dégâts de la pioche : base / I / II / III | 25 / 50 / 100 / 200 |
| Intervalle entre deux coups | 0,6 s |
| Chance de brillance : base / I / II (pioche et extracteur) | 5 % / 10 % / 15 % |
| Extracteur, dégâts par seconde : base / I / II | 20 / 30 / 45 |
| Puissance de lancer : I / II | × 1,35 / × 1,7 |
| Transport d'une géode, à la main / avec Pierre de vent | ~6 s / ~3 s (supposé) |
| Géodes livrées par minute, à la main / avec Pierre de vent / + pioche I | 6 / 9 / 10 (supposé) |
| Part de la production de l'extracteur qui arrive à l'ascenseur | 70 % (supposé) |
| Passage dans la cave de départ | ~1 min (supposé) |

Valeur moyenne d'une géode de charbon, brillance comprise : **2,2** à la pioche, **1,4** à l'extracteur.

## 3. Rythme estimé et revenu — À valider par l'équipe

| Moment | Événement | Revenu par minute |
| --- | --- | --- |
| 0 à 1 min | Cave, effondrement | ~0 |
| 1 à 3 min | Charbon à la main | ~13 |
| ~3 min | Pierre de vent (24) | ~20 |
| ~4,5 min | Pioche I (36) | ~22 |
| **~15 min** | **Premier extracteur (225)** | ~33 (pioche ~21 + extracteur ~12) |
| 15 à 54 min | Pioche chanceuse I, pioche II, lancer I (225 au total) | ~33 et plus |
| **~54 min** | **Accès à l'étage 2 (1 125)** | |
| Étage 2, avec pioche II | Fer à la main, ~6 géodes/min | ~200 |

**Sensibilité à la vitesse du joueur à la main :**

| Cadence manuelle | 1ᵉʳ extracteur | Étage 2 |
| --- | --- | --- |
| −30 % | ~20 min | ~70 min |
| comme supposé | ~15 min | ~54 min |
| +30 % | ~12 min | ~45 min |

**Pour revenir aux jalons sans toucher aux prix (non appliqué) :** multiplier `PurityFactor` par 3
(3, 3, 3, 6, 6, 6, 9, 9, 12, 12, 15). Premier extracteur vers 5 min 30 et étage 2 vers 19 min ;
un charbon vaudrait alors 3 à 15 pièces.

## 4. Gisements — À valider par l'équipe

| | Cave | Charbon (étage 1) | Fer (étage 2) |
| --- | --- | --- | --- |
| PV (GDD) | 100 | 100 | 1 000 |
| Nombre de gisements (supposé) | 1 | 4 | 3 |
| Réserve | 3 | 15 | 10 |
| Couche 1 : quantité, pureté | 3, 1–3 | 6, 1–3 | 4, 1–3 |
| Couche 2 : quantité, pureté | — | 6, 3–6 | 4, 3–6 |
| Couche 3 : quantité, pureté | — | 3, 6–9 | 2, 6–9 |
| Reformation complète après épuisement | jamais | 60 s | 90 s |

**Interprétation de l'orientation 2, à confirmer :**
- Pas de régénération unité par unité. Un gisement entamé garde sa réserve restante.
- Une fois vide, il se reforme **d'un bloc**, avec toutes ses couches, et recommence à la couche 1 (basse pureté).
- L'extracteur produit toujours à la pureté de la couche 1, et continue même quand la réserve est vide
  (il ne la consomme pas, §7.2).

Cela remplace la régénération continue du GDD §7.2.

- La pureté est tirée uniformément dans la plage de la couche. Environ 40 % des géodes minées atteignent 5 ou plus.
- La pureté 10 n'est pas obtenue par minage. Elle est réservée à la future fusion.
- Vider un gisement prend ~100 s à la main, plus que le délai de reformation : le joueur n'attend pas.

## 5. Boutique et objectifs de livraison — À valider par l'équipe

| Article | Étage | GDD | **Proposé** | Livraison demandée |
| --- | --- | --- | --- | --- |
| Plaque 1×1 | 1 | 20 | **9** | 3 charbons |
| Pierre de vent | 1 | 50 | **24** | 5 charbons |
| Pioche I | 1 | — | **36** | 8 charbons |
| Lancer I | 1 | — | **45** | 15 charbons |
| Pioche chanceuse I | 1 | — | **66** | 20 charbons, pureté ≥ 3 |
| Extracteur (puis × 2) | 1 | 500 | **225** | 30 charbons |
| Stabilisation | 1 | — | **66** | 35 charbons |
| Mode grille | 1 | — | **90** | 40 charbons |
| Pioche II | 1 | — | **114** | 45 charbons, pureté ≥ 3 |
| Extracteur renforcé I | 1 | — | **135** | 50 charbons, pureté ≥ 3 |
| Extracteur chanceux I | 1 | — | **66** | 60 charbons, pureté ≥ 3 |
| Accès à l'étage 2 | 1 | 2 500 | **1 125** | 30 charbons, pureté ≥ 5 |
| Feu de camp | 2 | 1 500 | **660** | 10 fers |
| Pioche III | 2 | — | **540** | 5 fers |
| Lancer II | 2 | — | **360** | 8 fers |
| Pioche chanceuse II | 2 | — | **660** | 12 fers, pureté ≥ 3 |
| Extracteur renforcé II | 2 | — | **900** | 15 fers, pureté ≥ 3 |
| Extracteur chanceux II | 2 | — | **660** | 18 fers, pureté ≥ 3 |
| Plaque 2×2 | 2 | 2 000 | **900** | 20 fers |
| Plaque 3×3 | 2 | 20 000 | **9 000** | 40 fers, pureté ≥ 5 |

- Chaque géode compte une seule fois par objectif, et pour tous les objectifs compatibles à la fois.
  Les quantités sont donc des totaux cumulés.

**Feu de camp :** 1 minerai toutes les 15 s (4/min). Un lingot rapporte environ 34 pièces de plus que le minerai :
le feu de camp est rentabilisé en environ 5 minutes d'usage.

## 6. Points de vigilance

- **Longue attente à l'étage 1 :** environ 40 minutes entre le premier extracteur et l'étage 2.
- **Dette (1 milliard) :** non modifiée. Avec des revenus aussi bas, elle est à revoir avant le jeu complet.
- **Étages 3 et plus (25 000 et au-delà) :** non modifiés, hors démo.
- **Saut de revenu à l'étage 2** (environ × 6).
- **Pioche de base sur le fer :** 40 coups, soit 24 s par géode. La pioche II est presque obligatoire.
- **Charbon de pureté 0 à 2 :** même valeur (1 pièce).

## 7. Non couvert

Éclairage, fusion, ancre temporelle, vitesse de déplacement et hauteur de saut : aucun n'apparaît dans les
tâches de démo des agents. Le fourneau, la catapulte, les portails et les plaques glissantes sont aussi écartés.
