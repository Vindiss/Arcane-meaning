# Revue : agent/06-construction/construction-pierre-vent (passe 2)

**Verdict : Fusionnable**

Les trois corrections de la passe 1 sont faites. Aucune nouvelle correction n'est demandée. Restent des points à essayer
en jeu et des tests qui n'ont jamais été exécutés.

Les chemins ci-dessous sont relatifs à `Source/Spellforge/`.

## Suivi de la passe 1

| Point | État | Constat |
| --- | --- | --- |
| C1. Replacement avec pivot décentré | Corrigé | `Private/Building/SFBuildComponent.cpp`, lignes 485 à 492 : la trace vise le centre de l'encombrement et le pivot est placé par `SFBuildMath::PivotAgainstSurface` (`Private/Building/SFBuildMath.cpp`, lignes 23 à 27), aussi utilisée ligne 248 pour le mode libre. Deux tests ajoutés (`Private/Building/Tests/SFBuildingTests.cpp`, lignes 42 à 49) ; leurs valeurs attendues sont justes à la relecture. |
| C2. Pas de 90° en dur | Corrigé | `GridViewAlignmentStep` (`Public/Building/SFBuildComponent.h`, lignes 142 à 145), utilisée ligne 299 du `.cpp` et listée dans les TODO-DESIGN du rapport. |
| C3. Paramètre mal nommé | Corrigé | `Public/Machines/SFWindStone.h`, ligne 62. |
| R1. Relâchement forcé | Documenté | Ajouté aux « Limites connues » et aux « Demandes » (sf-01 / sf-02). |
| R2. Stabilisation | Documenté | Points 12 et 13 de « Comment tester en jeu ». |
| R3. Grille du monde | Documenté | « Limites connues ». |
| R4. Couverture des tests | Partiel | Calcul du contact testé ; le reste est listé dans « Limites connues ». |
| R5. Contexte d'entrée | Corrigé | `Private/Building/SFBuildComponent.cpp`, lignes 63 à 66 et 93. |

## Vérifications

| Point | Résultat |
| --- | --- |
| Périmètre | Conforme : uniquement des ajouts, dans `Building/`, `Machines/` (avec leurs tests), le rapport de l'agent et la revue QA. Aucun `.uasset`, `.umap`, configuration ou fichier de `Core/`. |
| Commentaires en français | Conformes. |
| Préfixes SF | Conformes. |
| Valeurs de design en dur | Aucun écart relevé. |
| Découplage | Conforme : aucun include ni `Cast<>` vers la classe d'un autre agent. |
| Contrats | Utilisés sans modification. |
| Compilation | Réussie, lancée par la boucle. Non relancée dans cette revue. |
| Tests | 3 tests présents et pertinents, **jamais exécutés** (ni par l'agent, ni dans cette revue). |
| Rapport de l'agent | Présent, à jour, avec « À faire dans l'éditeur ». |

Revue faite par lecture du code : rien n'a été essayé en jeu. La conformité aux règles de jeu du GDD (§11, §12) n'a pas
été vérifiée à la source.

## Corrections attendues

Aucune.

## Remarques non bloquantes

### R6. Replacement près d'une surface que le centre ne traverse pas
`Private/Building/SFBuildComponent.cpp`, lignes 485 à 493.

`MoveToSafeDrop` ne déplace l'objet que si la trace vers son centre rencontre une surface. Si le centre reste du bon
côté mais à moins d'un demi-encombrement d'un mur ou du sol, l'objet, masqué et sans collision jusque-là, retrouve ses
collisions en partie enfoncé. La physique devrait l'en faire sortir, mais ce n'est pas vérifié, en particulier avec une
plaque 3×3 ou contre une surface mince. À essayer en jeu : regarder vers le sol, puis vers un mur proche, et lancer ou
lâcher sur un aperçu refusé.

### R7. À faire avant ou juste après la fusion
- Exécuter `Spellforge.Building` et `Spellforge.Machines` dans Session Frontend.
- Dérouler « Comment tester en jeu » du rapport de l'agent, points 12 à 14 compris.

VERDICT: FUSIONNABLE
