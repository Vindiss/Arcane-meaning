# SpellForge — consignes communes à tous les agents

Ce fichier est lu automatiquement par chaque session Claude Code ouverte dans le projet.
Il prime sur tes habitudes par défaut. En cas de doute sur une règle de jeu, on ne devine pas : on demande.

## 1. Le projet

- Jeu PC solo en vue FPS, sous **Unreal Engine 5.7**, module C++ `Spellforge` (`Source/Spellforge/`).
- Genre : incremental / sandbox physique. Univers médiéval fantastique au ton absurde.
- Pitch : un mineur endetté extrait des géodes, les transporte (à la main ou avec des machines magiques)
  jusqu'à un ascenseur suspendu au-dessus d'un gouffre, puis les vend pour s'améliorer.
- **Document de référence** : `docs/GDD_SpellForge_v0.2.pdf`. Les décisions de la section 2 priment sur lui.
- **Périmètre de la démo** : cave de départ + étage 1 (charbon) + étage 2 (fer, feu de camp, lingots).
  Rien au-delà de l'étage 2 n'est à développer pour l'instant.

## 2. Décisions récentes (priment sur le GDD)

- **Combo supprimé** : pas de minuterie, pas de compteur, pas de multiplicateur. La branche `Combo` est obsolète.
- **Ascenseur** : départ **manuel** via un **levier posé au sol près de l'ascenseur, un levier par étage**.
  Quand le joueur l'actionne, le levier joue une **animation de va-et-vient**, puis l'ascenseur monte (10 s),
  vend tout ce qui est encore dedans en haut, et redescend automatiquement (10 s).
- **Géode** : 1 géode = 1 unité de minerai. Coque rocheuse commune + cœur propre au type de minerai.
  **Pureté 0 à 10** fixée à la création, selon la couche du gisement. La **brillance** se cumule avec la pureté.
- **Formule de vente** : pas encore définie. Elle doit rester paramétrable (DataTable / UPROPERTY), jamais codée en dur.
- **Boutique** : une boutique physique par étage, ouverte par un parchemin magique. Les articles se débloquent
  par des objectifs de livraison de minerais (type, quantité, pureté minimale), puis s'achètent avec de l'argent.
- **HUD** : l'argent uniquement.

## 3. Architecture

- **Logique en C++**, préfixe `SF` : `ASF…` (acteurs), `USF…` (objets, composants, subsystems), `ISF…` (interfaces), `FSF…` (structs), `ESF…` (enums).
- **Les Blueprints dérivent des classes C++** et ne portent que le tuning, les meshes, les sons, les VFX et les animations.
- Les systèmes ne se connaissent pas entre eux : ils passent par les **contrats partagés** (`Source/Spellforge/Public/Core/`,
  décrits dans `docs/contracts.md`) : interfaces, structs, Gameplay Tags, délégués des subsystems.
  Jamais de `#include` vers la classe d'un autre agent, jamais de `Cast<>` vers elle.
- Les valeurs de design (prix, HP, durées, probabilités) sont des `UPROPERTY(EditDefaultsOnly)` ou des lignes de DataTable,
  jamais des constantes dans le code.
- Le projet contient déjà beaucoup de logique en Blueprint (`BP_Ascenseur`, `BP_Gisement`, `BP_Mineral_Base`, `BP_ItemBase`,
  `BP_Drill`, `BP_MagicShop`, `BP_Plate1x1`, `WBP_HUDPlayer`…). Lis-les pour comprendre le comportement attendu,
  puis écris la classe C++ parente équivalente. **Tu ne modifies pas ces Blueprints** : le reparentage se fait dans l'éditeur, par l'humain.

## 4. Règle de commentaire (obligatoire)

- **Chaque fonction C++** a un bloc `/** */` au-dessus de sa déclaration dans le `.h` : rôle, `@param`, `@return`.
- **Chaque Event / délégué** (déclaration `DECLARE_DYNAMIC_MULTICAST_DELEGATE…`, `BlueprintImplementableEvent`, `BlueprintNativeEvent`, handler `On…`) est commenté de la même façon : quand il est déclenché, et par qui.
- Chaque `UPROPERTY` exposée a une `Category` et un commentaire `/** */` d'une ligne.
- Chaque Event Blueprint que tu crées dans un nouvel asset a un nœud **Comment**.
- Les commentaires sont en **français**.

Exemple :

```cpp
/**
 * Inflige des dégâts d'extraction au gisement. Fait apparaître une géode quand les PV tombent à 0.
 * @param Damage       Dégâts infligés par la pioche ou la foreuse.
 * @param ShinyChance  Probabilité (0-1) que la géode générée soit brillante.
 * @param Source       Acteur à l'origine du coup (joueur ou foreuse).
 * @return true si une géode a été générée par ce coup.
 */
virtual bool ApplyMiningDamage_Implementation(float Damage, float ShinyChance, AActor* Source) override;
```

## 5. Propriété des dossiers

Un agent ne crée ou ne modifie des fichiers **que dans ses dossiers**, plus son propre rapport dans `docs/reports/`. Tout le reste est en lecture seule pour lui.
`Public/` et `Private/` sont sous `Source/Spellforge/`.

| Agent | C++ | Assets (nouveaux uniquement) |
| --- | --- | --- |
| sf-00-orchestrateur | — | `CLAUDE.md`, `.claude/`, `docs/` (sauf `docs/reports/`), `scripts/` |
| sf-01-core | `Public/Core/`, `Private/Core/`, `Spellforge.Build.cs`, `Spellforge.h/.cpp` | `Content/00_core/`, `Config/DefaultGameplayTags.ini`, `Config/DefaultEngine.ini` (collision uniquement) |
| sf-02-joueur | `Public/Player/`, `Private/Player/` | `Content/10_Characters/SF/` |
| sf-03-minage | `Public/Mining/`, `Private/Mining/` | `Content/20_Systems/Mining/` |
| sf-04-ascenseur | `Public/Economy/`, `Private/Economy/`, `Public/Elevator/`, `Private/Elevator/` | `Content/20_Systems/Elevator/` |
| sf-05-boutique | `Public/Shop/`, `Private/Shop/` | `Content/20_Systems/Shop/` |
| sf-06-construction | `Public/Building/`, `Private/Building/`, `Public/Machines/`, `Private/Machines/` | `Content/20_Systems/Building/`, `Content/20_Systems/Machines/` |
| sf-07-level | `Public/World/`, `Private/World/` | `Content/70_environment/SF/` |
| sf-08-ui | `Public/UI/`, `Private/UI/` | `Content/40_UI/`, `Content/60_Audio/SF/` |
| sf-09-qa | `Private/Tests/` | `docs/reports/revue-*.md` |
| sf-10-equilibrage | — | `docs/balancing/` (propositions en CSV / Markdown) |

## 6. Interdits

- Modifier un `.uasset` ou un `.umap` **existant** : le dépôt n'a pas Git LFS, un conflit binaire serait impossible à fusionner.
  Si une modification d'asset existant est nécessaire, note-la dans la section « À faire dans l'éditeur » de ton rapport.
- Modifier les dossiers d'un autre agent, ou les contrats de `Core/` si tu n'es pas sf-01-core
  (besoin d'un changement de contrat → écris-le dans ton rapport, section « Demandes »).
- Toucher aux branches `main` ou `agents/dev` : tu travailles uniquement sur ta branche de tâche. Pas de merge, pas de push.
- `git push --force`, `git rebase` d'une branche partagée, `git reset --hard`.
- Inventer une valeur marquée « à définir » dans le GDD : mets une valeur provisoire exposée en UPROPERTY avec le commentaire `// TODO-DESIGN : valeur provisoire`.
- Lancer l'éditeur Unreal. Tu compiles uniquement en ligne de commande (section 8).

## 7. Git

- `main` : branche de l'équipe. Seul l'humain y fusionne.
- `agents/dev` : branche d'intégration des agents, dérivée de `main`. L'humain y fusionne les tâches relues.
- Branche de tâche : `agent/<nn>-<nom>/<tache>`, dérivée de `agents/dev`, dans ton worktree.
- Commits petits et fréquents, message : `[sf-03] Ajoute la réserve et la régénération des gisements`.

## 8. Compiler

Depuis la racine de ton worktree :

```bash
powershell.exe -ExecutionPolicy Bypass -File scripts/Compiler.ps1
```

Le script appelle `Build.bat SpellforgeEditor Win64 Development` sur le `.uproject` de ton worktree.
Le chemin du moteur est dans `scripts/config.ps1` (`$UEPath`). La première compilation d'un worktree est longue (plusieurs minutes) : c'est normal.
Une tâche n'est pas finie tant que la compilation n'affiche pas `Result: Succeeded`.

## 9. Fin de tâche

1. Compilation réussie.
2. Tests : au moins un test d'automatisation (`Private/Tests/` de ton système si tu en as un, sinon décris un test manuel précis).
3. Rapport `docs/reports/<nom-de-ta-branche-avec-des-tirets>.md` avec ces sections :
   - **Ce qui change** (classes créées, fonctions principales)
   - **Contrats utilisés**
   - **À faire dans l'éditeur** (Blueprint à reparenter, asset à placer, valeur à régler), pas à pas
   - **Comment tester en jeu**
   - **Demandes** (changements de contrat, besoins pour un autre agent)
   - **TODO-DESIGN** (valeurs provisoires à valider)
4. Commit final, puis tu annonces « Tâche terminée » avec le nom de la branche.
