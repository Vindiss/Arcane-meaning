# Revue QA : agent/03-minage/gisement-charbon

- Commit relu : `82d8223` (refonte `176b9c5`), comparé à `agents/dev` (`9d36b77`, avec Joueur et Ascenseur)
- Date : 11/12/2026. Remplace la revue du commit `80994de`
- **Verdict : Fusionnable**, sous réserve d'exécuter les 7 tests `Spellforge.Mining` dans l'éditeur avant la fusion

Aucun écart bloquant dans la branche. La revue repose sur la lecture du code et sur la compilation.
**Aucun test ni scénario en jeu n'a été exécuté** (lancement de l'éditeur interdit).

**À traiter à part (sf-02)** : `agents/dev` ne compile pas sans unity, à cause d'un fichier du Joueur (voir D1).
La branche Minage n'en est pas la cause et la build normale réussit.

Les chemins `Private/…` et `Public/…` sont relatifs à `Source/Spellforge/`.

## Condition avant fusion

Tools > Session Frontend > Automation, filtre `Spellforge.Mining`, lancer les 7 tests. Attendu : tous verts.
À la lecture, je n'ai trouvé aucune raison d'échec, que `DepositHP` du charbon vaille 100 ou 1500.

Avant les essais en jeu (pas avant la fusion) : passer `DepositHP` de `Ore.Coal` à 1500 dans `DT_Ores`. Avec 100, un
gisement ne donne qu'une géode. La valeur actuelle de l'asset n'a pas été vérifiée.

## Vérifications

| Point | Résultat |
| --- | --- |
| Périmètre | Conforme : 10 fichiers ajoutés, dans `Public/Mining/`, `Private/Mining/` et le rapport de l'agent |
| `.uasset` / `.umap` | Aucun ajouté ni modifié |
| Commentaires (§4) | Conforme : fonctions, events Blueprint et `UPROPERTY` exposées commentés en français, avec `Category` |
| Préfixes | Conforme |
| Valeurs de design | Exposées en `UPROPERTY`, provisoires marquées `TODO-DESIGN` |
| Cast et includes | Conforme : `Cast<ASFDrill>` et `Cast<ASFDeposit>` visent des classes du même agent |
| Contrats | Utilisés sans modification. `Core/` intact |
| Compilation de la branche | `Result: Succeeded` avec `scripts/Compiler.ps1` (incrémentale) |
| Compilation fusionnée avec `agents/dev` | Build normale à froid : `Result: Succeeded`. Sans unity : échec sur D1 seul ; avec D1 corrigé dans une copie temporaire, `Result: Succeeded` |
| Tests | 7 tests présents et pertinents, non exécutés (voir m1) |
| Rapport de l'agent | Présent, avec « À faire dans l'éditeur » (voir m2) |

## Refonte du gisement

Conforme à la décision de l'équipe, vérifié à la lecture :

- Pioche et foreuse ajoutent leurs dégâts au même compteur ; la réserve a disparu du code.
- Une géode par tranche de `HPPerGeode` PV perdus, excès reporté, plusieurs géodes possibles sur un gros coup.
- La couche, donc la pureté, dépend des PV restants au début de la tranche. Avec 1500 PV et 100 PV par géode :
  5 géodes par couche.
- L'outil dont le coup franchit le seuil fixe la brillance et le point de sortie.
- À 0 PV : épuisement, puis reformation complète. L'état et le minuteur sont sauvegardés.

L'ancienne règle R1 est **tranchée**. L'ancien point m2 (dégâts perdus à chaque géode) est **corrigé** : il ne reste
que l'excès du coup qui épuise le gisement. Les corrections demandées au rapport de l'agent (ancien m3) sont faites.

## Intégration avec Joueur et Ascenseur (à la lecture)

| Liaison | Constat |
| --- | --- |
| Pioche → gisement | `ASFPickaxe::ApplyHit` appelle `ISFMineable` avec le joueur en `Source` : les géodes sortent au gisement |
| Prise et lancer → géode | `USFGrabComponent` et `ASFGeode` appliquent la même vitesse de lancer, sans impulsion en double |
| Ascenseur → géode | Profil `SF_Ore` et `ISFSellable` : la géode est détectée, vendue puis détruite |

## Points mineurs (non bloquants)

- **m1. Les tests ne déclenchent jamais `BeginPlay`.** `Private/Mining/Tests/SFMiningTests.cpp`, `FTestWorld`. Restent
  à vérifier en jeu : le minuteur de la foreuse, le `Tick` de reformation, l'état au `BeginPlay`,
  `BroadcastOreMined` et les améliorations.
- **m2. Rapport de l'agent dépassé depuis la fusion du Joueur.** `docs/reports/agent-03-minage-gisement-charbon.md` :
  - lignes 105 à 119 : la pioche mine désormais les gisements et les géodes se saisissent. La « pioche simulée » du
    Level Blueprint n'est plus nécessaire ;
  - ligne 80 : seul `BP_BasicQuarry` et l'ancienne pioche Blueprint restent concernés, pas la pioche `ASFPickaxe` ;
  - ligne 123 : les demandes à sf-02 sont satisfaites.

## Hors périmètre de la branche

- **D1 (sf-02). `agents/dev` ne compile pas sans unity.** `Public/Player/SFPlayerStatics.h:28` écrit
  `const struct FGameplayTag&` dans `namespace SFPlayer` sans déclaration préalable, ce qui désigne un type
  `SFPlayer::FGameplayTag`. `Private/Player/SFPlayerStatics.cpp:25` échoue alors (erreur C2664).
  La build unity le masque par l'ordre des fichiers ; un changement de regroupement peut la casser.
  Correctif : ajouter `struct FGameplayTag;` avant le namespace, puis retirer `struct` ligne 28.
  La revue Joueur ne l'avait pas détecté.

## À suivre après la fusion

- **Vérifier en jeu** : les géodes éjectées devant le gisement arrêtent la trace de la pioche. Vérifier qu'elles ne
  gênent pas le minage.
- **Gisement de la cave** : avec `ReformationDelay` = 0 (proposé par l'agent), ses PV perdus sont sauvegardés mais les
  géodes au sol ne le sont pas. Quitter la partie avant de les vendre les fait perdre définitivement. À attribuer
  avant la fin de la démo.
- **sf-00** : la fiche `.claude/agents/sf-03-minage.md` (lignes 13 et 18) décrit encore la réserve, et
  `CLAUDE.md` §2 ne mentionne pas sa suppression.
- **sf-10** : `docs/balancing/propositions-demo.md` (lignes 88 à 90) suppose une réserve et une foreuse sans fin en
  couche 1. La foreuse sort maintenant les trois couches et épuise le gisement. `DT_Ores.csv` garde `DepositHP` = 100 :
  un réimport écraserait la valeur 1500.
- **sf-06 (foreuse constructible)** : appeler `SetDrillActive(false)` sur l'aperçu de construction.
