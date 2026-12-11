# Revue QA : agent/01-core/contrats-phase0

- Commit relu : `cd58d4e` (corrections `0f6cbff` à `cd58d4e`), comparé à `agents/dev` (`9acc393`)
- Date : 11/12/2026, seconde passe (première passe sur `4483852` : « À corriger »)
- **Verdict : Fusionnable**, sous réserve d'exécuter les 8 tests `Spellforge.Core` dans l'éditeur avant la fusion

Tous les points de la première passe sont corrigés. La revue repose sur la lecture du code, du moteur UE 5.7 et sur
la compilation. **Aucun test ni scénario en jeu n'a été exécuté** (lancement de l'éditeur interdit).

Les chemins `Private/…` et `Public/…` sont relatifs à `Source/Spellforge/`.

## Condition avant fusion

Ouvrir Tools > Session Frontend > Automation, filtrer `Spellforge.Core` et lancer les 8 tests. Attendu : tous verts,
sans `ensure` dans le log. À la lecture, je n'ai trouvé aucune raison d'échec.

Les chemins de `USFSaveSubsystem` (fermeture, nouvelle partie, fichier illisible) ne sont couverts par aucun test
automatique. Les scénarios manuels sont dans le rapport de l'agent, section « Comment tester en jeu ».

## Suivi de la première passe

| Point | État | Constat |
| --- | --- | --- |
| B1. Outer des tests | Corrigé | Les subsystems ont une `UGameInstance` transitoire comme Outer ; `UGameInstance` n'a pas de contrainte `Within` |
| M1. Recollecte après `EndPlay` | Corrigé | `SaveGame` ignore les mondes en destruction ; la collecte a lieu avant `EndPlay` |
| M2. `DeleteSaveGame` annulé | Corrigé | Sauvegarde vierge appliquée partout ; dépend de la nouvelle règle de `ISFSaveable` (voir S1) |
| M3. Fichier illisible écrasé | Corrigé, un cas limite reste (m6) | Copie de secours, blocage si la copie échoue, version plus récente refusée |
| m1. Objets inscrits | Corrigé | Collectés à la destruction du monde |
| m2. Réentrance | Corrigé | Diffusion après la boucle, test dédié |
| m3. `TODO-DESIGN` | Corrigé | `DepositHP`, `Mass` |
| m4. Tests de sauvegarde et de prix | Corrigé | Passage de 3 à 8 tests |
| m5. Ordre de fermeture | Documenté | `Public/Core/SFSaveable.h` |
| R1. Périmètre | Clos | Le rapport de l'agent indique que l'humain confirme l'exception sur `docs/contracts.md` |
| R2. Boutique | Traité côté socle | Trois champs ajoutés à `FSFShopItemRow`, achats sauvegardés (voir S2) |
| R3. Réglages du joueur | Attribué à sf-08 | |

## Vérifications

| Point | Résultat |
| --- | --- |
| Périmètre des nouveaux commits | Conforme : `Core/`, `docs/contracts.md`, rapport de l'agent |
| `.uasset` / `.umap` existants | Aucun modifié |
| Commentaires (§4) | Conforme sur les ajouts |
| Préfixes, Cast, includes | Conforme |
| Contrats | Ajouts compatibles avec la version précédente, `docs/contracts.md` à jour |
| Compilation | `Result: Succeeded` : reconstruction à froid d'une copie de `cd58d4e`, `-DisableUnity`, tous les `.cpp` du module compilés |
| Fusion | Aucun fichier modifié des deux côtés |

## Point mineur restant (non bloquant)

- **m6. Fichier tronqué avec un en-tête valide.** `Private/Core/SFSaveSubsystem.cpp`, `ReadSaveFromDisk`.
  `UGameplayStatics::LoadGameFromMemory` renvoie l'objet même si la désérialisation échoue après l'en-tête. Un tel
  fichier (écriture interrompue par un plantage, par exemple) serait pris pour valide, avec des champs par défaut,
  puis réécrit sans copie de secours. Piste, pour une tâche ultérieure : conserver une copie de la dernière
  sauvegarde avant chaque écriture.

## À suivre après la fusion

- **S1. Règle `ISFSaveable`.** `ReadFromSave` doit remplacer l'état, et une sauvegarde vierge doit ramener à la
  nouvelle partie. Rien ne doit être vidé dans `EndPlay` ni `Deinitialize`. À vérifier à chaque revue des agents
  qui implémentent l'interface.
- **S2. Équilibrage (sf-10).** `SellValue.csv` est à adapter (`CurveFloat` pour la pureté, `float` unique pour la
  brillance) et `DT_ShopItems.csv` doit recevoir les colonnes `PricePerPurchaseMultiplier`, `GrantedUpgradeTag` et
  `GrantedUpgradeLevel`. Sans elles, les valeurs par défaut s'appliquent : l'extracteur reste à prix fixe et aucun
  article n'accorde d'amélioration.
- **S3. Boutique (sf-05).** Respecter l'ordre d'achat décrit dans `docs/contracts.md`.
