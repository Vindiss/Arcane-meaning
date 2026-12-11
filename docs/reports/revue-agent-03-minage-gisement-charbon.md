# Revue QA : agent/03-minage/gisement-charbon

- Commit relu : `80994de`, comparé à `agents/dev` (`6c90c57`)
- Date : 11/12/2026
- **Verdict : Fusionnable**, sous réserve d'exécuter les 6 tests `Spellforge.Mining` dans l'éditeur avant la fusion.
  Une règle de jeu reste à trancher (R1).

Aucun écart bloquant. La revue repose sur la lecture du code, du GDD, du moteur UE 5.7 et sur la compilation.
**Aucun test ni scénario en jeu n'a été exécuté** (lancement de l'éditeur interdit).

Les chemins `Private/…` et `Public/…` sont relatifs à `Source/Spellforge/`.

## Condition avant fusion

Tools > Session Frontend > Automation, filtre `Spellforge.Mining`, lancer les 6 tests. Attendu : tous verts.
À la lecture, je n'ai trouvé aucune raison d'échec.

## Vérifications

| Point | Résultat |
| --- | --- |
| Périmètre | Conforme : 10 fichiers ajoutés, dans `Public/Mining/`, `Private/Mining/` et le rapport de l'agent |
| `.uasset` / `.umap` | Aucun ajouté ni modifié |
| Commentaires (§4) | Conforme : fonctions, events Blueprint et `UPROPERTY` exposées commentés en français, avec `Category` |
| Préfixes | Conforme |
| Valeurs de design | Exposées en `UPROPERTY`, provisoires marquées `TODO-DESIGN` |
| Cast et includes | Conforme. `Cast<ASFDrill>` (`Private/Mining/SFDeposit.cpp:94`) vise une classe du même agent |
| Contrats | Utilisés sans modification. `Core/` intact |
| Compilation | `Result: Succeeded` : `scripts/Compiler.ps1` dans le worktree, puis reconstruction à froid d'une copie de la branche avec `-DisableUnity`, sans avertissement sur le code du module |
| Tests | 6 tests présents et pertinents, non exécutés (voir m1) |
| Rapport de l'agent | Présent, avec « À faire dans l'éditeur » (voir m3) |

## Règle à trancher (non bloquant pour la fusion)

- **R1. Pioche et foreuse sur le même gisement : le dernier coup décide de tout.**
  `Private/Mining/SFDeposit.cpp:94-129`. Les deux sources remplissent le même compteur `DamageTaken`. L'auteur du coup
  qui atteint les PV maximaux fixe seul la consommation de réserve, la pureté, la chance de brillance et le point de
  sortie. Conséquences, déduites du code :
  - le joueur inflige 90 % des PV et la foreuse achève : géode de pureté couche 1, réserve non consommée ;
  - la foreuse inflige 90 % et le joueur achève : une unité de réserve est consommée ;
  - réserve vide : la foreuse entame le gisement, la pioche ne peut rien faire (`SFDeposit.cpp:95`) ;
  - la reformation remet aussi à zéro la progression de la foreuse (`SFDeposit.cpp:183`).

  Le GDD §7.2 dit que la pioche consomme la réserve et pas la foreuse, mais ne traite pas leur usage simultané.
  Le rapport de l'agent n'en parle pas. **À décider par l'équipe** : garder des PV partagés tels quels, séparer la
  progression pioche / foreuse, ou interdire de miner à la pioche un gisement équipé d'une foreuse.

## Points mineurs (non bloquants)

- **m1. Les tests ne déclenchent jamais `BeginPlay`.** `Private/Mining/Tests/SFMiningTests.cpp:29-40`. Le monde de test
  n'a pas de GameMode : `World->BeginPlay()` ne fait pas démarrer les acteurs. Restent non couverts : le minuteur de la
  foreuse, le `Tick` de recharge, l'état initial au `BeginPlay`, l'application d'une sauvegarde à un acteur démarré,
  `BroadcastOreMined` et le niveau d'amélioration lu dans le subsystem. À vérifier en jeu.
- **m2. DPS réel de la foreuse inférieur à la valeur réglée.** `Private/Mining/SFDrill.cpp:142`. L'excès du dernier coup
  est perdu. Avec 100 PV et un coup toutes les 0,5 s : 30 DPS donne environ 28,6, et 45 DPS donne 40. L'estimation de
  `docs/balancing/propositions-demo.md` utilise les valeurs nominales. À signaler à sf-10.
- **m3. Rapport de l'agent à corriger.** `docs/reports/agent-03-minage-gisement-charbon.md` :
  - ligne 62 : « La ligne `Item.Ingot.Iron` semble absente ». La chaîne et son `DisplayName` figurent dans
    `DT_Ores.uasset` : la ligne existe très probablement. À confirmer en ouvrant la table.
  - ligne 82 : « il reste 11 unités » n'est affiché nulle part. Préciser d'afficher `GetRemainingUnits` avec un
    `Print String`.

## À suivre après la fusion

- **sf-02 (pioche)** : passer le pawn en `Source`, comme le demande le rapport de l'agent.
- **sf-06 (foreuse constructible)** : appeler `SetDrillActive(false)` sur l'aperçu de construction.
- Les géodes au sol ne sont pas sauvegardées alors que la réserve consommée l'est : elles sont perdues au rechargement
  (signalé par l'agent, « Non couvert »). À attribuer avant la fin de la démo.
