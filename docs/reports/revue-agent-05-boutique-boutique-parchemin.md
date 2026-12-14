# Revue QA : agent/05-boutique/boutique-parchemin

- Commit relu : `5435449`, comparé à `agents/dev` (`34be66c`, base commune `c4940cf`)
- Date : 14/12/2026
- **Verdict : Fusionnable**, sous réserve d'exécuter les 6 tests `Spellforge.Shop` dans l'éditeur avant la fusion.

Aucun écart bloquant. Les corrections m1 à m6 sont mineures. La revue repose sur la lecture du code.
**Aucun test ni scénario en jeu n'a été exécuté** (lancement de l'éditeur interdit).

Les chemins `Private/…` et `Public/…` sont relatifs à `Source/Spellforge/`.

## Condition avant fusion

Tools > Session Frontend > Automation, filtre `Spellforge.Shop`, lancer les 6 tests. Attendu : tous verts.
À la lecture, je n'ai trouvé aucune raison d'échec.

## Vérifications

| Point | Résultat |
| --- | --- |
| Périmètre | Conforme : 18 fichiers ajoutés, dans `Public/Shop/`, `Private/Shop/` (tests compris) et le rapport de l'agent |
| `.uasset` / `.umap` | Aucun ajouté ni modifié |
| Commentaires (§4) | Conforme : fonctions, events Blueprint, handlers et `UPROPERTY` exposées commentés en français, avec `Category`. Aucun délégué déclaré |
| Préfixes | Conforme |
| Valeurs de design | Exposées en `UPROPERTY` et marquées `TODO-DESIGN` (`MaxItemDistance`, `MessageDuration`) |
| Cast et includes | Conforme : seulement `Core/` et les fichiers de la boutique. Le seul `Cast<>` de gameplay vise `ASFShopItem`, classe du même agent |
| Contrats | Utilisés sans modification. `Core/` intact |
| Compilation | Réussie, d'après la compilation lancée par la boucle. Non relancée par la revue |
| Tests | 6 tests présents et pertinents, non exécutés (voir m6) |
| Rapport de l'agent | Présent et complet, avec « À faire dans l'éditeur » (voir m1 et m2) |
| Fusion | `agents/dev` n'a avancé que sur `scripts/` depuis la base : aucun conflit attendu |

## Corrections attendues (non bloquantes)

- **m1. La foreuse et la plaque achetées sont payées mais inutilisables ou perdues.**
  `docs/reports/agent-05-boutique-boutique-parchemin.md:42-43`. Le rapport demande de renseigner `ItemClass` pour
  `Machine.Drill` et `Machine.Plate.1x1`. `ASFDrill` (`Public/Mining/SFDrill.h:18`) n'est ni `ISFGrabbable` ni
  `ISFSaveable` : elle reste au point de livraison, loin de tout gisement, et disparaît au rechargement alors que l'achat
  reste compté. La plaque utilise l'ancienne interface de prise. L'agent le signale dans « Demandes », mais pas à l'étape
  qui active ces achats.
  *Attendu :* ajouter à ces deux lignes un avertissement : laisser `ItemClass` vide (article « Indisponible », rien n'est
  débité) tant que sf-03 et sf-06 n'ont pas rendu ces objets portables et sauvegardés, ou accepter explicitement cette
  limite pour un essai. La correction des classes revient à sf-03 et sf-06.

- **m2. Deux précautions de placement manquent.**
  `docs/reports/agent-05-boutique-boutique-parchemin.md:68` et `:71`.
  - Un présentoir dont le point d'apparition est dans la boîte d'une zone d'achat fait acheter l'article dès son
    apparition, sans geste du joueur. *Attendu :* demander de tenir les présentoirs hors des zones.
  - Un `ItemDisplayMesh` sans collision simple ne peut pas simuler la physique : l'article ne serait pas saisissable
    (`Private/Shop/SFShopItem.cpp:28-33`). *Attendu :* le préciser à l'étape 3.

- **m3. Commentaire inexact sur l'ordre des diffusions.**
  `Private/Shop/SFPurchaseZone.cpp:95-96`. « L'article quitte le monde avant les diffusions » : `TrySpend` (ligne 87)
  diffuse déjà `OnMoneyChanged` avant `Item->Destroy()`. Aucun écouteur actuel ne rachète l'article, donc pas de bug
  observable.
  *Attendu :* corriger le commentaire (« avant les diffusions de la progression »).

- **m4. La boîte des zones reste visible en jeu.**
  `Private/Shop/SFShopZone.cpp:19`, `Volume->SetHiddenInGame(false)`. Le fil de fer de débogage s'affichera pour le
  joueur.
  *Attendu :* le confirmer comme repère provisoire (et le noter dans le rapport), ou le masquer et laisser le Blueprint
  porter le visuel.

- **m5. La zone de livraison suppose que `CanBeGrabbed` faux signifie « tenu ».**
  `Private/Shop/SFDeliveryZone.cpp:48-52`. Le contrat autorise aussi un refus pour une autre raison (lingot trop chaud,
  `Public/Core/SFGrabbable.h`). Un tel objet posé dans la zone ne compterait pas tant qu'il refuse la prise. Sans effet
  aujourd'hui : aucun objectif de `DT_ShopItems.csv` ne demande de lingot.
  *Attendu :* documenter cette limite dans le commentaire et dans le rapport.

- **m6. Comportements non testés.**
  `Private/Shop/Tests/SFShopTests.cpp`. Aucun test ne couvre le rappel d'un article égaré
  (`Private/Shop/SFShopDisplay.cpp`, `RefreshDisplay` avec `MaxItemDistance`, et `Interact`), ni le fait que la zone
  d'achat ignore un article tenu puis le traite une seule fois (`Private/Shop/SFPurchaseZone.cpp:48-66`).
  *Attendu :* ajouter ces deux tests à l'occasion.

## Observations (rien à corriger dans cette branche)

- `docs/contracts.md`, tableau des interfaces : il prévoit `ISFInteractable` sur les « zones de boutique ». Seuls le
  parchemin et le présentoir l'implémentent ; les zones agissent au dépôt d'un objet. À aligner par sf-01-core si ce choix
  est retenu.
- Prix de l'étage 2 : le rapport donne 1 125, comme `docs/balancing/DT_ShopItems.csv`. Le contenu de
  `DT_ShopItems.uasset` n'a pas été vérifié : à contrôler dans l'éditeur.
- Les demandes à sf-03 et sf-06 (persistance et portage des machines) sont à planifier avant de tester les achats de
  machines en conditions réelles.

VERDICT: FUSIONNABLE
