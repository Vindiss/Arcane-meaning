# Revue QA : agent/04-ascenseur/levier-ascenseur

- Commit relu : `2d65e3c`, comparé à `agents/dev` (`6c90c57`)
- Date : 11/12/2026
- **Verdict : Fusionnable**, sous réserve d'exécuter les 3 tests `Spellforge.Elevator` dans l'éditeur avant la fusion.
  Une règle de jeu reste à confirmer (R1) et le rapport de l'agent est à compléter (m1).

Aucun écart bloquant. La revue repose sur la lecture du code, du GDD et des chaînes de texte de quelques assets, et sur
la compilation. **Aucun test ni scénario en jeu n'a été exécuté** (lancement de l'éditeur interdit).

Les chemins `Private/…` et `Public/…` sont relatifs à `Source/Spellforge/`.

## Condition avant fusion

Tools > Session Frontend > Automation, filtre `Spellforge.Elevator`, lancer les 3 tests. Attendu : tous verts.
À la lecture, je n'ai trouvé aucune raison d'échec.

## Vérifications

| Point | Résultat |
| --- | --- |
| Périmètre | Conforme : 11 fichiers ajoutés, dans `Public/Elevator/`, `Private/Elevator/` et le rapport de l'agent |
| `.uasset` / `.umap` | Aucun ajouté ni modifié |
| Commentaires (§4) | Conforme : fonctions, délégués, events Blueprint et `UPROPERTY` exposées commentés en français, avec `Category` |
| Préfixes | Conforme |
| Valeurs de design | Exposées en `UPROPERTY`, une non marquée provisoire (m3) |
| Cast et includes | Conforme : seulement `Core/` et les fichiers de l'agent, aucun `Cast<>` |
| Contrats | Utilisés sans modification. `Core/` intact |
| Compilation | `Result: Succeeded` : `scripts/Compiler.ps1` dans le worktree (déjà à jour), puis reconstruction à froid d'une copie de la branche avec `-DisableUnity`, sans avertissement sur le code du module |
| Tests | 3 tests présents et pertinents, non exécutés (voir m5) |
| Rapport de l'agent | Présent, avec « À faire dans l'éditeur » (voir m1) |
| Fusion | La branche part de la tête actuelle de `agents/dev` : aucun conflit |

## Règle à confirmer (non bloquant pour la fusion)

- **R1. Après la vente, l'ascenseur ne revient pas forcément à l'étage de départ.**
  `Private/Elevator/SFElevator.cpp:239-256`. Sans appel en attente, il rejoint l'étage débloqué le plus profond. Une
  fois l'étage 2 acheté, un départ depuis l'étage 1 finit à l'étage 2, et le joueur resté à l'étage 1 doit le rappeler.
  `CLAUDE.md` dit « redescend automatiquement » sans préciser où. Le rapport de l'agent décrit ce comportement sans dire
  que l'équipe l'a choisi. **À confirmer par l'équipe.**

  Le rapport indique en revanche que l'ascenseur unique partagé est une décision de l'équipe. Elle n'apparaît pas dans
  `CLAUDE.md` §2, pas plus que les appels entre étages et les appels mémorisés : **à y consigner (sf-00)**. Le GDD §8.2
  interdit de rappeler l'ascenseur avant la fin de son cycle ; les appels mémorisés ne l'interrompent pas.

## Points mineurs (non bloquants)

- **m1. « À faire dans l'éditeur » ne signale pas la dépendance du HUD à `BP_Ascenseur`.**
  `docs/reports/agent-04-ascenseur-levier-ascenseur.md`, étape 4 (« Retirer `BP_Ascenseur` »).
  `WBP_HUDPlayer` référence `BP_Ascenseur` (événements de combo, minuterie). Après le retrait, le HUD actuel risque de ne
  plus se mettre à jour, argent compris, ou de lever des « Accessed None ». À vérifier dans l'éditeur. L'affichage de
  `USFEconomySubsystem::GetMoney` revient à sf-08 : à ajouter aux « Demandes ». En attendant, tester avec un
  `Print String`. `BP_Ascenseur` est aussi présent dans `LVL_Blockout-Mine-L0` et `LVL_Blockout-Mine-Hub`.
- **m2. Un appel en attente peut partir pendant le va-et-vient du levier.**
  `Private/Elevator/SFElevatorLever.cpp:115-116` et `Private/Elevator/SFElevator.cpp:107-118`. Le texte annonce
  « Envoyer l'ascenseur à la surface ». Si la pause de 3 s expire pendant les 0,6 s d'animation, l'ascenseur part vers
  l'autre étage avec son chargement, et le levier ne fait qu'un appel mémorisé : le joueur doit l'actionner à nouveau.
  Cas rare, à corriger lors d'une prochaine tâche (réserver le départ dès `Interact`, par exemple).
- **m3. Valeur provisoire non marquée.** `Public/Elevator/SFElevator.h:149`. `TravelEaseExponent = 2` n'a pas le
  commentaire `// TODO-DESIGN` et manque dans le tableau TODO-DESIGN du rapport (CLAUDE.md §6).
- **m4. Un objet vendable évalué à 0 est quand même détruit.** `Private/Elevator/SFElevator.cpp:283-295`. Avec une ligne
  absente de `DT_Ores`, le minerai disparaît sans rapporter ; seul un avertissement est écrit dans le log. Acceptable si
  c'est voulu, à surveiller à l'ajout des lingots.
- **m5. Limites des tests.** `Private/Elevator/Tests/SFElevatorTests.cpp`. Les objets sont attachés à la cabine et
  `BeginPlay` n'est pas appelé. Restent non couverts : le transport physique, `WakeContents`, la recherche automatique de
  l'ascenseur par le levier, le maintien d'un objet non vendable et la diffusion sur `USFEventsSubsystem`.

## À suivre après la fusion

- **Compatibilité avec sf-03** : `ASFGeode` (branche `agent/03-minage/gisement-charbon`) implémente `ISFSellable` et met
  sa coque au profil `SF_Ore` : le volume de l'ascenseur devrait la détecter. À vérifier en jeu après les deux fusions.
- **sf-08** : brancher le HUD sur `USFEconomySubsystem::OnMoneyChanged` (voir m1).
- **sf-01** : demande de l'agent d'ajouter l'étage au contrat de l'ascenseur.
- **Équipe** : le joueur peut-il monter dans la louche jusqu'à la surface (question de l'agent) ?
- **À vérifier dans l'éditeur** : `DT_ShopItems.uasset` contient les chaînes `GrantedUpgradeTag`,
  `GrantedUpgradeLevel` et `Upgrade.Floor.2`, mais le CSV de `docs/balancing/` n'a pas les colonnes d'amélioration.
  Un réimport de ce CSV viderait le tag : à signaler à sf-10.
