# Revue : agent/06-construction/construction-pierre-vent

**Verdict : À corriger**

Trois corrections sont attendues, toutes courtes. Le périmètre, les contrats et le découplage sont respectés.

Les chemins ci-dessous sont relatifs à `Source/Spellforge/`.

## Vérifications

| Point | Résultat |
| --- | --- |
| Périmètre | Conforme : 14 fichiers ajoutés, dans `Building/`, `Machines/` (avec leurs tests) et le rapport de l'agent. Aucun `.uasset`, `.umap` ou fichier de configuration. |
| Commentaires en français | Conformes, sauf C3. |
| Préfixes SF | Conformes. |
| Valeurs de design en dur | Un écart (C2). |
| Découplage | Conforme : aucun include ni `Cast<>` vers la classe d'un autre agent. |
| Contrats | Utilisés sans modification (`ISFGrabbable`, `USFProgressionSubsystem`, `SFCollision`, tags). |
| Compilation | Réussie, lancée par la boucle. Non relancée dans cette revue. |
| Tests | 3 tests présents, **jamais exécutés** (ni par l'agent, ni dans cette revue). Couverture partielle (R4). |
| Rapport de l'agent | Présent, avec « À faire dans l'éditeur ». |

Revue faite par lecture du code : rien n'a été essayé en jeu. Le PDF du GDD n'a pas pu être ouvert sur ce poste, donc
la conformité aux règles de jeu citées (§11, §12) n'a pas été revérifiée à la source.

## Corrections attendues

### C1. `MoveToSafeDrop` confond le pivot et le centre de l'encombrement
`Private/Building/SFBuildComponent.cpp`, lignes 478 à 487.

- La ligne 485 calcule `Support`, un demi-encombrement mesuré depuis le **centre de la boîte**.
- La ligne 487 l'applique au **pivot** de l'acteur (`SetActorLocation`), et la ligne 478 trace aussi vers le pivot.
- `BoxCenter`, lu ligne 484, n'est jamais utilisé. Les lignes 246 et 331 le compensent correctement.

Avec un mesh dont le pivot n'est pas au centre (à la base, par exemple), ce que peut être `SM_Magic_Fan` (non vérifié),
l'objet replacé après un lancer ou un lâcher sur aperçu refusé peut se retrouver enfoncé dans le mur ou le sol, ou
décalé. Le cube et les plaques, centrés, ne montrent pas le défaut.

Attendu : tracer vers `Location + Rotation.RotateVector(BoxCenter)`, puis placer le pivot à
`ImpactPoint + ImpactNormal * Support - Rotation.RotateVector(BoxCenter)`.

### C2. Pas d'alignement de 90° codé en dur
`Private/Building/SFBuildComponent.cpp`, ligne 296.

`SFBuildMath::SnapAngle(..., 90.f)` fixe le pas d'alignement du lacet de la vue sur la grille. C'est un réglage de jeu,
distinct de `GridRotationStep` (30°), et il n'est pas modifiable.

Attendu : une `UPROPERTY` commentée, avec `Category`, à côté de `GridRotationStep`
(`Public/Building/SFBuildComponent.h`, ligne 139).

### C3. Nom de paramètre faux dans le commentaire
`Public/Machines/SFWindStone.h`, ligne 62.

Le commentaire documente `@param HalfAngle`, mais le paramètre de `IsInCone` (ligne 65) s'appelle `ConeHalfAngle`.

Attendu : `@param ConeHalfAngle`.

## Remarques non bloquantes

### R1. Un relâchement forcé pose l'objet
`Private/Building/SFBuildComponent.cpp`, ligne 178.

La pose est déduite d'une vitesse nulle. Or le composant de saisie relâche aussi à vitesse nulle sans action du joueur
(`Private/Player/SFGrabComponent.cpp`, lignes 208 à 211 et 223 à 226 : objet devenu non physique, ou resté trop loin).
Si l'aperçu est valide à ce moment, l'objet est téléporté dessus. Le cas paraît rare, l'objet masqué n'ayant plus de
collision. Le contrat ne permet pas de distinguer les deux cas : à ajouter aux « Demandes » (sf-01 / sf-02).

### R2. Pose avec la stabilisation : à essayer en jeu
`Private/Building/SFBuildComponent.cpp`, ligne 187, et `Private/Building/SFBuildable.cpp`, lignes 96 à 106 et 157 à 163.

`PlaceAt` ne fige pas : seul un contact physique le fait. Un objet posé à fleur sur le **côté** d'un autre, sans appui
dessous, peut tomber avant ou sans événement de contact, et se figer plus bas que l'aperçu. À ajouter aux points de
« Comment tester en jeu ». Vérifier aussi le contact avec la cabine d'ascenseur : un objet figé ne simule plus et
pourrait rester en l'air quand elle part.

### R3. Grille du monde contre un mur non constructible
`Private/Building/SFBuildComponent.cpp`, ligne 319.

La hauteur est calée sur les multiples de `GridCellSize` à partir de Z = 0. Si le sol n'est pas à un multiple, l'objet
visé près du sol sur un mur chevauche le sol (refus) ou flotte.

### R4. Couverture des tests
`Private/Building/Tests/SFBuildingTests.cpp` et `Private/Machines/Tests/SFMachinesTests.cpp`.

Seuls les calculs purs, l'encombrement d'une plaque et le cycle figer / saisir / lâcher sont couverts. Rien ne teste
`NotifyReleased` (pose, lancer, refus), `ComputeGridPlacement`, la stabilisation au contact ou à l'achat, ni l'arrêt du
vent par un obstacle (`IsReachedByWind`). Un test du replacement avec un pivot décentré accompagnerait utilement C1.

### R5. Contexte d'entrée jamais retiré
`Private/Building/SFBuildComponent.cpp`, lignes 60 à 64 et 85 à 88.

`EndPlay` ne retire pas `IMC_SF_Build` du sous-système Enhanced Input. Si le pion est recréé, les contextes
s'accumulent. Un `RemoveMappingContext` dans `EndPlay` suffit.

VERDICT: A_CORRIGER
