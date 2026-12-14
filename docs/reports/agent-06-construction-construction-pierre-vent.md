# Rapport sf-06-construction : construction, Pierre de vent et plaques

Branche : `agent/06-construction/construction-pierre-vent`.

- **Compilation** : `Result: Succeeded` (`scripts/Compiler.ps1`).
- **Tests** : 3 tests compilés, **aucun exécuté** (lancement de l'éditeur interdit). **Rien n'a été essayé en jeu.**

## Ce qui change

Tout est dans `Public|Private/Building/` et `Public|Private/Machines/`. Aucun asset, aucun fichier de configuration.

| Classe | Rôle | Fonctions principales |
| --- | --- | --- |
| `ASFBuildable` | Base saisissable des objets de construction | `PlaceAt`, `Stabilize`, `Unstabilize`, délégués `OnPlaced`, `OnStabilizedChanged` |
| `USFBuildComponent` | Aperçu, modes libre et grille, rotation, touche E | `CycleBuildMode`, `RotateStep`, `ToggleTargetActivation`, délégués `OnBuildModeChanged`, `OnPlacementValidityChanged` |
| `ASFPlate` | Plaque 1×1, 2×2 ou 3×3 (`SizeInMeters`) ; arrête le vent | |
| `ASFWindStone` | Pousse les objets dans un cône | `ToggleActivation`, `IsBlowing`, délégué `OnWindChanged` |
| `SFBuildMath` | Calculs de grille, de rotation et de contact | `SnapAngle`, `SnapToCells`, `SupportExtent`, `PivotAgainstSurface` |

Le feu de camp (phase 3) et la sauvegarde des objets posés (seconde tâche) ne sont pas faits.

### Contrôles

| Touche | Effet |
| --- | --- |
| RMB | saisir l'objet de construction (inchangé) ; l'aperçu remplace l'objet tenu |
| A bref | poser sur l'aperçu ; sur un aperçu refusé, l'objet est simplement lâché |
| A long | lancer (inchangé) |
| B | mode libre / grille (grille seulement si achetée) |
| Molette / Ctrl + molette / Alt + molette | lacet / tangage / roulis : 5° en libre, 30° sur grille |
| E | allumer ou éteindre la Pierre de vent visée |

E et la molette sont des contrôles **absents du GDD**, créés en C++ par `USFBuildComponent`. E a été choisie parce
que RMB sert déjà à saisir la pierre.

### Choix de comportement

- Mode libre : 0,5 m entre le joueur et le bord de l'objet, le long du regard ; contre la surface visée si elle est plus proche.
- Mode grille : cases de 1 m du monde, ou accroche contre la face de l'objet visé, alignée sur son cap.
- Sans stabilisation, un objet posé en l'air **tombe** depuis son aperçu.
- La Pierre de vent souffle dès qu'elle est lâchée, sauf si on l'a éteinte avant ; reprise en main, elle se tait.
  La prendre ne la rallume pas automatiquement si elle avait été éteinte.
- Le vent traverse les objets libres ; le décor, les objets figés et les plaques l'arrêtent.

## Contrats utilisés

- `ISFGrabbable` : implémenté par `ASFBuildable`.
- `USFProgressionSubsystem` : `GetUpgradeLevel`, `OnUpgradeChanged` (`Upgrade.Build.Grid`, `Upgrade.Build.Stabilization`).
- `SFCollision` : profils `SF_Grabbable` et `SF_BuildPreview`, canaux `SF_Grabbable` et `SF_Ore`.
- `ISFInteractable` n'est **pas** utilisé : RMB interagit avant de saisir, la pierre ne pourrait plus être prise.

## À faire dans l'éditeur

Ajouter un nœud **Comment** à chaque événement Blueprint créé.

### 1. Joueur
1. `BP_SFCharacter` > Add Component > **SFBuild** (`USFBuildComponent`).
2. `BP_SFPlayerController`, `Receive Build Mode Cycle Requested` : remplacer l'appel à `TurnOn/Off` par
   `Get Controlled Pawn` → `Get Component by Class (SFBuildComponent)` → `Cycle Build Mode`. Mettre à jour le commentaire.
3. `BP_SFCharacter` : supprimer la fonction ou l'événement `TurnOn/Off` et le nœud `IA_ActivateBuild`. Avant de
   supprimer la variable `CurrentLook` et son calcul, vérifier avec **Find References** qu'elle ne sert à rien d'autre.
4. Vérifier qu'aucune action restante de `IMC_Default` n'utilise **E** ou la **molette**.

### 2. Matériaux d'aperçu (dans `Content/20_Systems/Building/`)
1. Créer `M_SF_BuildPreview` : Blend Mode Translucent, paramètre `Color`, opacité environ 0,4.
2. Créer `MI_SF_PreviewValid` (vert) et `MI_SF_PreviewInvalid` (rouge).
3. Les assigner sur le composant `SFBuild` de `BP_SFCharacter`. Sans eux, l'aperçu a l'aspect de l'objet et le refus
   ne se voit pas.

### 3. Plaques (dans `Content/20_Systems/Building/`)
1. Créer `BP_SFPlate1x1`, `BP_SFPlate2x2`, `BP_SFPlate3x3`, enfants de **SFPlate**.
2. `Size In Meters` = 1, 2, 3. Garder le mesh cube ; matériau `M_Plate1x1` si voulu.

### 4. Pierre de vent (dans `Content/20_Systems/Machines/`)
1. Créer `BP_SFWindStone`, enfant de **SFWindStone**.
2. Mesh = `/Game/Asset/3D_Mesh/SM_Magic_Fan`, échelle 1. Il lui faut une **collision simple**, sinon la physique ne
   s'active pas ; si elle manque, dupliquer le mesh dans `20_Systems/Machines/` et l'ajouter sur la copie.
3. Placer la flèche `WindOrigin` **au centre du mesh** et la tourner vers la face qui souffle. Posée au ras du sol,
   elle verrait le sol comme un obstacle.
4. Sur `On Wind Changed` : sons `SFX_Rbx_PowerOn`, `SFX_Rbx_FanLoop`, `SFX_Rbx_PowerOff`.

### 5. Boutique et niveaux
- Dans `DT_ShopItems`, `ItemClass` des lignes `Machine.Plate.*` et `Machine.WindStone` doit pointer sur ces nouveaux BP.
- Les anciens `BP_BuildBase`, `BP_MagicFan` et `BP_Plate1x1` posés dans les niveaux ne sont pas compatibles : les remplacer.

## Comment tester en jeu

**Tests automatiques** : Tools > Session Frontend > Automation, filtrer `Spellforge.Building` et `Spellforge.Machines`.

**Préparation** : placer dans la cave un `BP_SFWindStone`, une plaque de chaque taille et quelques géodes
(`BP_SFGeode`), sur un sol plat.

**Attention** : les commandes `sf.Build.*` sont enregistrées dans la sauvegarde. Pour repartir de zéro, supprimer
`Saved/SaveGames/SpellForge_Save.sav`.

1. RMB sur la pierre : elle disparaît, un aperçu apparaît devant. B : rien ne change (grille non achetée).
2. Molette : l'aperçu tourne de 5°. Ctrl et Alt + molette : les deux autres axes.
3. A bref : la pierre se pose sur l'aperçu et souffle. Mettre une géode devant : elle est poussée. Sur le côté ou
   derrière : rien.
4. Viser la pierre, E : elle s'arrête. E : elle repart.
5. Poser une plaque entre la pierre et la géode : la géode n'est plus poussée.
6. Console : `sf.Build.UnlockGrid`, puis reprendre la pierre et B : l'aperçu se cale sur des cases de 1 m et tourne de 30°.
7. Poser une plaque 1×1 au sol, en viser une autre juste à côté : elles se touchent sans se chevaucher. Viser le dessus
   d'une plaque : la suivante se pose dessus.
8. Ctrl + molette trois fois : plaque dressée. La poser, puis viser son dessus ou le sol à côté pour prolonger le mur.
9. Viser un emplacement occupé : aperçu rouge ; A bref lâche l'objet sans le téléporter.
10. A long : l'objet est lancé.
11. Console : `sf.Build.UnlockStabilization`. Lancer une plaque : elle se fige au premier contact. RMB : elle reste
    saisissable.

12. Stabilisation achetée, mode grille : poser une plaque à fleur sur le **côté** d'une autre, sans appui dessous.
    Vérifier qu'elle reste à la hauteur de l'aperçu : `PlaceAt` ne fige pas, seul un contact le fait.
13. Stabilisation achetée : poser un objet dans la cabine d'ascenseur puis la faire partir. Un objet figé ne simule
    plus et pourrait rester en l'air.
14. Avec `BP_SFWindStone` (pivot peut-être décentré) : lâcher ou lancer contre un mur, sur aperçu refusé. La pierre
    ne doit pas s'enfoncer dans le mur.

Points à surveiller en particulier, faute d'essai en jeu : l'accroche sur les côtés d'une plaque (la tranche de 10 cm
est difficile à viser), la réponse de la prise avec une plaque 3×3, la force du vent sur une géode.

## Limites connues

- Les objets posés **ne sont pas sauvegardés** : un article acheté est perdu au rechargement, jusqu'à la seconde tâche.
- Une pose est déduite d'une vitesse nulle. Si la prise relâche d'elle-même (objet devenu non physique ou resté trop
  loin) alors que l'aperçu est valide, l'objet est posé sur l'aperçu.
- Grille du monde : les hauteurs sont des multiples de 1 m depuis Z = 0. Contre un mur non constructible, si le sol
  n'est pas à un multiple, la case du bas est refusée ou l'objet flotte.
- Les tests ne couvrent pas la pose, le lancer, le refus, le calcul sur grille, la stabilisation au contact ou à
  l'achat, ni l'arrêt du vent par un obstacle.
- L'encombrement et les collisions de placement ne tiennent compte que du mesh racine.
- Porté, l'objet n'est plus visible en main, seul son aperçu l'est. RMB + souris tourne l'objet masqué, sans effet sur
  l'aperçu.

## Demandes

- **sf-01 (contrats) / sf-02 (joueur)** : permettre à `OnGrabReleased` de distinguer un lâcher voulu d'un
  relâchement forcé.
- **sf-05 (boutique)** : faire apparaître les `ASFBuildable` achetés dans un espace dégagé, sur le sol.
- **sf-03 (minage)** : l'extracteur constructible n'est pas dans cette tâche ; à planifier.
- **sf-00 / équipe** : ajouter E et la molette aux contrôles du GDD ; planifier la sauvegarde des objets posés.

## TODO-DESIGN

| Valeur | Où | Provisoire |
| --- | --- | --- |
| Collisions du mode libre | `bFreeModeBlocksOverlap` | chevauchement refusé |
| Alignement du cap de la vue sur la grille | `GridViewAlignmentStep` | 90° |
| Portée en mode grille / portée de E | `USFBuildComponent` | 500 cm / 300 cm |
| Vent : portée, demi-angle | `ASFWindStone` | 500 cm ; 25° |
| Vent : poussée, part au bout du cône, masse ignorée | `ASFWindStone` | 1500 cm/s² ; 0,6 ; oui |
| Masse de la pierre | `ASFBuildable::MassKg` | 15 kg |
| Plaque : épaisseur, masse | `ASFPlate` | 10 cm ; 60 kg/m² |
