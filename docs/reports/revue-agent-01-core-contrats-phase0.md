# Revue QA : agent/01-core/contrats-phase0

- Commit relu : `4483852`, comparé à `agents/dev` (`fb5f756`)
- Date : 11/12/2026
- **Verdict : À corriger**

Le socle est complet, bien commenté, et il compile. Quatre points sont à corriger avant la fusion : les tests
et trois cas de perte ou de résurrection de la sauvegarde.

Les écarts ci-dessous viennent de la lecture du code du projet et du moteur UE 5.7. **Aucun test ni scénario en jeu
n'a été exécuté** (lancement de l'éditeur interdit).

Les chemins `Private/…` et `Public/…` sont relatifs à `Source/Spellforge/`.

## Vérifications

| Point | Résultat |
| --- | --- |
| Périmètre | Conforme avec deux réserves (R1) |
| `.uasset` / `.umap` existants | Aucun modifié |
| Commentaires (§4) | Conforme |
| Préfixes SF, pas de Cast ni d'include vers un autre agent | Conforme (seul `Cast` : `USFSaveGame`, classe du socle) |
| Valeurs de design en dur | Un écart mineur (m3) |
| Contrats | Créés par sf-01-core, `docs/contracts.md` concorde avec le code relu |
| Compilation | `Result: Succeeded` (voir ci-dessous) |
| Tests | Présents, mais deux sur trois devraient échouer (B1) ; sauvegarde non testée (m4) |
| Rapport de l'agent | Présent, avec « À faire dans l'éditeur » |
| Fusion | `agents/dev` n'a avancé que sur `docs/` (sf-10) : aucun fichier commun |

Compilation : `scripts/Compiler.ps1` répond `Target is up to date`, `Result: Succeeded`. Un second passage avec
`-DisableUnity` a recompilé `SFCoreTests.cpp`, relié le module et réussi. Les autres objets étaient déjà à jour :
ce n'est pas une reconstruction complète. Le seul avertissement vu (`IncludeOrderVersion`) vient des `.Target.cs`.

## À corriger

### B1. Les tests créent des subsystems dans un Outer interdit (bloquant)

`Private/Core/Tests/SFCoreTests.cpp:65` et `:112`

`UGameInstanceSubsystem` est déclaré `Within = GameInstance`. `NewObject<USFEconomySubsystem>(GetTransientPackage())`
viole cette règle. Dans l'éditeur, `StaticAllocateObjectErrorTests` (`UObjectGlobals.cpp`) émet alors un
avertissement et un `ensureMsgf(false)`. L'erreur de l'`ensure` devrait faire échouer au moins le premier de ces
tests exécuté dans la session. Hors éditeur, le même appel déclenche un `check`.

Le rapport de l'agent annonce « ils doivent tous être verts » sans exécution.

Piste : créer un `UGameInstance` transitoire et le passer comme Outer. Faire confirmer le résultat par une
exécution des trois tests `Spellforge.Core` dans l'éditeur.

### M1. À la fermeture, les acteurs sont collectés une seconde fois après leur EndPlay

`Private/Core/SFSaveSubsystem.cpp:49-52`, `:69-75`, `:296-303`

L'ordre du moteur est le même en PIE (`TeardownPlaySession`) et en jeu (`UGameEngine::PreExit`) :

1. `BeginTearingDown` : `HandleWorldBeginTearDown` collecte les acteurs (état correct).
2. `World->EndPlay`.
3. `GameInstance->Shutdown` : `Deinitialize` appelle `SaveGame()`, qui **recollecte** les mêmes acteurs.

La seconde collecte écrase la première avec l'état d'après `EndPlay`. Exemple : un gestionnaire de constructions
(sf-06) vide sa liste dans `EndPlay`, puis `WriteToSave` fait `RemoveRecordsInCategory` et réécrit une liste vide.
Toutes les constructions sont perdues à la fermeture.

Piste : dans ce chemin, ne pas recollecter les acteurs d'un monde dont `bIsTearingDown` est vrai.

### M2. `DeleteSaveGame` est annulé à la fermeture

`Private/Core/SFSaveSubsystem.cpp:112-118`, `:49-52`

La fonction supprime le fichier, mais les subsystems gardent argent, objectifs et améliorations. La sauvegarde
automatique ou celle de fermeture réécrit alors l'ancienne progression. Une « nouvelle partie » est impossible,
même en quittant le jeu juste après, et aucune API ne remet les subsystems à zéro.

Piste : remettre à zéro l'état des subsystems `ISFSaveable`, ou suspendre toute écriture jusqu'à une nouvelle partie.

### M3. Une sauvegarde illisible est écrasée par une sauvegarde vide

`Private/Core/SFSaveSubsystem.cpp:160-176`

Si le fichier existe mais ne se charge pas, une sauvegarde vide le remplace en mémoire avec un simple `Warning`.
La prochaine écriture (15 min ou fermeture) détruit le fichier d'origine. `SaveVersion` n'est pas non plus vérifié
au chargement.

Piste : copier le fichier illisible avant toute écriture, ou bloquer la sauvegarde automatique dans ce cas.

## Mineurs (à traiter dans la même passe si possible)

- **m1. Objets inscrits non collectés au changement de niveau.** `SFSaveSubsystem.cpp:269` exclut les acteurs
  inscrits via `RegisterSaveable`, et `:301` n'appelle que `CollectFromWorldActors`. Un acteur inscrit (ou un
  composant inscrit) détruit avec le monde perd son état depuis la dernière écriture.
- **m2. Réentrance dans `RegisterDelivery`.** `SFProgressionSubsystem.cpp:60-79` diffuse
  `OnObjectiveProgressChanged` (`:73`) pendant l'itération de `Objectives`, en gardant la référence `Delivered`
  (`:70`, relue `:75`). Un écouteur Blueprint qui rappelle `RegisterObjective` ou `RegisterDelivery` peut
  invalider les deux. Piste : diffuser après la boucle, comme pour `UnlockItem`.
- **m3. Valeurs provisoires sans `// TODO-DESIGN`.** `Public/Core/SFDataTableRows.h:32` (`DepositHP = 100`) et
  `:36` (`Mass = 10`).
- **m4. Aucun test de sauvegarde**, alors que c'est la partie la plus délicate du socle. Un aller-retour
  `WriteToSave` / `ReadFromSave` et `SetRecord` / `SerializeSaveGameProperties` se testent sans disque.
  `ComputeSellValue` n'est testé que sur un minerai invalide.
- **m5. Ordre de fermeture non garanti.** Un subsystem `ISFSaveable` d'un autre agent désinitialisé avant
  `USFSaveSubsystem` et qui vide son état dans `Deinitialize` serait sauvegardé vide. À documenter sur
  `ISFSaveable` : ne rien vider dans `Deinitialize`.

## Réserves et remarques (non bloquantes)

- **R1. Périmètre.**
  - `Private/Test.cpp` et `Public/Test.h` sont supprimés hors des dossiers listés dans CLAUDE.md §5. La consigne
    `.claude/agents/sf-01-core.md` (étape 1) le demande explicitement : accepté. L'orchestrateur peut aligner le tableau.
  - `docs/contracts.md` appartient à sf-00 selon §5. Le rapport de l'agent indique une exception validée par
    l'humain, ce que cette revue ne peut pas vérifier : **à confirmer à la fusion**.
- **R2. À arbitrer avant le gel des contrats** (demandes de `agent/10-equilibrage`, déjà dans `agents/dev`) :
  - `SellValue.csv` est une CurveTable (`PurityFactor`, `ShinyFactor`), alors que le socle attend un `CurveFloat`
    (`PurityMultiplierCurve`) et un `float` (`ShinyMultiplier`) ;
  - `FSFShopItemRow` n'exprime ni le prix qui double par extracteur, ni l'amélioration (tag, niveau) que donne un article.
- **R3. Réglages du joueur.** GDD §18.1 les liste dans la sauvegarde. Le socle les renvoie à `UGameUserSettings`,
  qui ne stocke pas seul la souris, le FOV ou les volumes : désigner l'agent qui en est chargé.
