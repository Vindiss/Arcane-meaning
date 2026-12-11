# Rapport sf-02-joueur : personnage, interaction, prise et pioche

Branche : `agent/02-joueur/interaction-grab`.

- **Compilation** : `Result: Succeeded` (`scripts/Compiler.ps1`).
- **Tests** : 4 tests compilés, **aucun exécuté** (lancement de l'éditeur interdit). Rien n'a été essayé en jeu.

Décisions de l'humain appliquées :
- `BP_FirstPersonCharacter` est **dupliqué** en `BP_SFCharacter` ; le **sprint** (Maj) est conservé.
- Le joueur commence **les mains vides**. La pioche est un objet placé dans le niveau, **saisissable comme les autres**.
- Une fois ramassée, elle est tenue en main comme un outil : le clic mine, elle n'est ni lancée ni tournée.
- **Un seul objet à la fois** : il faut lâcher la pioche pour prendre autre chose. Elle n'est **jamais masquée**.

## Ce qui change

Tout est dans `Public/Player/` et `Private/Player/`. Aucun asset ni fichier de configuration modifié.

| Classe | Rôle | Fonctions principales |
| --- | --- | --- |
| `ASFCharacter` | Parent C++ du personnage | `MoveInput`, `LookInput`, `PrimaryUse`, `Start/StopGrabInput`, `Start/StopReleaseInput`, `GetPickaxe`, `FindToolAttachment` |
| `ASFPlayerController` | Entrées et options | `SetFieldOfView`, `SetMouseSensitivity`, `RequestBuildModeCycle` |
| `USFGrabComponent` | PhysicsHandle | `TryGrab`, `DropObject`, `ThrowObject`, `ComputeThrowSpeed` |
| `USFInteractionComponent` | Trace depuis la vue | `TraceTarget`, `TryInteract`, délégué `OnFocusChanged` |
| `ASFPickaxe` | Pioche saisissable, tenue en main | `Swing`, `ApplyHit`, événements `OnEquipped`, `OnDropped`, `OnSwingStarted`, `OnSwingImpact` |
| `SFPlayer` (namespace) | Aides internes | point de vue, trace, valeur par niveau |

### Contrôles

| Touche | Mains vides | Objet porté | Pioche en main |
| --- | --- | --- | --- |
| ZQSD, Espace, Maj | déplacement, saut, sprint | idem | idem |
| LMB | rien | rien | coup de pioche (un par clic) |
| RMB | interagir avec la cible, sinon la prendre | maintenu + souris : tourner ; bref : interagir sans lâcher | interagir seulement |
| A bref | rien | lâcher | lâcher |
| A maintenu | rien | charger, puis lancer au relâchement | lâcher au relâchement (pas de lancer) |
| B | `OnBuildModeCycleRequested` | idem | idem |

Les entrées sont créées en C++ (priorité 1, au-dessus de `IMC_Default`). On peut les remplacer par des assets dans les
valeurs par défaut du contrôleur : fournir alors le contexte **et** toutes les actions.

## Contrats utilisés

- `ISFInteractable` : appelé par le joueur.
- `ISFGrabbable` : `CanBeGrabbed`, `OnGrabbed`, `OnGrabReleased`. Un objet ordinaire doit en plus avoir un corps physique
  simulé. `ASFPickaxe` l'implémente : elle s'attache à la main dans `OnGrabbed` et retombe dans `OnGrabReleased`.
- `ISFMineable` : `ApplyMiningDamage`, avec le personnage en `Source`.
- `USFProgressionSubsystem::GetUpgradeLevel` : `Upgrade.Pickaxe.Damage`, `Upgrade.Pickaxe.Shiny`, `Upgrade.Throw.Power`.
  Le niveau est lu au moment du coup ou du lancer, donc sans abonnement à `OnUpgradeChanged`.
- `SFCollision::Profile_Grabbable` : mesh de la pioche (qui ignore en plus le joueur).

## À faire dans l'éditeur

Créer les nouveaux assets dans `Content/10_Characters/SF/`. Ajouter un nœud **Comment** à chaque événement Blueprint créé.

### 1. Personnage `BP_SFCharacter`
1. Dupliquer `Content/FirstPerson/Blueprints/BP_FirstPersonCharacter` en `BP_SFCharacter`.
2. Class Settings > Parent Class > **SFCharacter**.
3. Supprimer les événements repris en C++ : `IA_Move`, `IA_Look`, `IA_MouseLook`, `IA_Jump`, `IA_Sprint`, `IA_LMB`,
   `IA_RMB`, `IA_EquipItem`, l'événement de molette lié à l'objet tenu.
4. Supprimer la logique de prise et de lancer devenue morte (`Grab Object`, `ThrowChargeUpdate`, `RotateHeld`,
   composant `PhysicsHandle`). Compiler après chaque groupe.
5. **Garder** les bruits de pas, la création du HUD, le menu pause, le parchemin de boutique et la construction.
6. Reporter les valeurs des variables `Walk Speed` et `Sprint Speed` dans `Normal Walk Speed` et `Sprinting Walk Speed`.
7. `Charge Shake Class` = `BPCS_ThrowCharge`.
8. Vérifier que le composant des bras s'appelle `FirstPersonMesh` et qu'il a le socket `HandGrip_R`. Sinon, ajuster
   `Tool Attach Component Name` et `Tool Socket Name` (à défaut, la pioche est attachée à la caméra).

### 2. Contrôleur et mode de jeu
1. Dupliquer `BP_FirstPersonPlayerController` en `BP_SFPlayerController`, parent **SFPlayerController**. La copie garde
   `IMC_Default` (construction, menu) et le gestionnaire de caméra.
2. Dupliquer `BP_FirstPersonGameMode` en `BP_SFGameMode` : Default Pawn = `BP_SFCharacter`, Player Controller =
   `BP_SFPlayerController`.
3. Dans `LVL_Mine-L0` : World Settings > GameMode Override = `BP_SFGameMode`.

### 3. Relais de la touche B
La touche B est maintenant consommée par le contexte C++ : l'événement `IA_ActivateBuild` du personnage **ne se déclenche
plus**. Dans `BP_SFPlayerController`, implémenter `Receive Build Mode Cycle Requested` et appeler la logique de
construction (ou abonner la construction à `On Build Mode Cycle Requested`).

### 4. Pioche `BP_SFPickaxe`
1. Blueprint enfant de **SFPickaxe**. `ToolMesh` = `/Game/Asset/3D_Mesh/SM_Fantasy_Iron_Pickaxe`.
2. Vérifier que le mesh a une **collision simple**. Elle est nécessaire pour **viser la pioche** et pour qu'elle retombe. Si
   elle manque, dupliquer le mesh dans `10_Characters/SF/` et ajouter la collision sur la copie.
3. `On Swing Started` : animation (reprendre la timeline de `BP_BasicPickaxe`).
4. `On Swing Impact` : son `/Game/Asset/Sound/Outils/Pick/pickaxe-blow`.
5. **Ne pas** réimplémenter `On Grabbed` ni `On Grab Released` (cela remplacerait le code C++) : utiliser `On Equipped`
   et `On Dropped`.
6. Régler `Socket Grip Offset` pour la tenue en main.
7. Placer un exemplaire de `BP_SFPickaxe` **dans la cave, près du point de départ** (Player Start), posé au sol.

### 5. Blueprints qui testent l'ancien personnage
`BP_SFCharacter` est une copie, pas un enfant : tout `Cast To BP_FirstPersonCharacter` échouera. Assets concernés :
- `Content/20_Systems/Parcho/BP_MagicShop` ;
- `Content/20_Systems/Bottomless_Hole/Bottomless_hole` ;
- `Content/20_Systems/Items/Tools_Items/Children/BP_BasicPickaxe` (remplacé par `BP_SFPickaxe`) ;
- `Content/20_Systems/Parcho/OLD/BP_Parchemin` et `OLD_BP/BP_GisementBase` (anciens).

Pour chacun : remplacer le cast par `Cast To BP_SFCharacter`, ou mieux par `Cast To Character` si seul le type importe.

### 6. Objets saisissables existants
Les Blueprints actuels (`BP_ItemBase`, minerais, constructions) n'implémentent pas `ISFGrabbable` : **ils ne peuvent pas
être pris**. En attendant les classes de sf-03 et sf-06 : Class Settings > Interfaces > ajouter **SFGrabbable**, puis
implémenter `Can Be Grabbed` pour renvoyer **true** (la valeur par défaut est false) et activer Simulate Physics.

## Comment tester en jeu

**Tests automatiques** : Tools > Session Frontend > Automation, filtrer `Spellforge.Player`, lancer les 4 tests
(`Stats`, `Grab`, `Interaction`, `Pickaxe`).

**Préparation manuelle** : un cube `BP_SFTestCube` (acteur avec mesh en Simulate Physics, interface `SFGrabbable`,
`Can Be Grabbed` = true) et un `BP_SFPickaxe` près du point de départ.

1. Au départ, les mains sont vides et LMB ne fait rien.
2. ZQSD, Espace, Maj : déplacement, saut, sprint. La souris verticale n'est pas inversée.
3. Regarder la pioche, RMB : elle passe en main. LMB : animation. Deux clics rapides : un seul coup (0,6 s).
4. Pioche en main, RMB sur le cube : rien. La pioche reste visible.
5. A (bref ou long) : la pioche tombe au sol devant le joueur, sans tremblement ni lancer.
6. RMB sur le cube : il est porté. RMB sur la pioche : rien (RMB tourne le cube).
7. RMB maintenu + souris : le cube tourne, la caméra ne bouge pas.
8. A bref : le cube tombe sans être projeté. Reprendre la pioche : même geste qu'à l'étape 3.
9. Lâcher la pioche, reprendre le cube, maintenir A environ 1,2 s : tremblement croissant, puis lancer au relâchement.
10. Porter le cube contre un angle de mur et s'éloigner : la prise se rompt sans projeter le cube.
11. Cube en main (puis pioche en main), RMB bref sur un objet interactif : il réagit et rien n'est lâché.
12. Lâcher la pioche face à un mur : elle reste du bon côté du mur.
13. Console, pendant le jeu : appeler `SetUpgradeLevel(Upgrade.Throw.Power, 2)` depuis un Blueprint de test : le cube va
    plus loin.
14. Les gisements existants ne réagissent pas à la nouvelle pioche : attendre ceux de sf-03 (`ISFMineable`).

## Limites connues

- La pioche **n'est pas sauvegardée** : après un chargement, elle est de nouveau à son emplacement dans le niveau.
- La pioche peut être lâchée **dans le gouffre** et être alors perdue : plus de minage à la main jusqu'au rechargement.
- Non repris de l'ancien Blueprint : molette (distance et rotation de l'objet tenu) et gel d'objet, absents des contrôles
  du GDD.
- L'ancien Blueprint semble utiliser E pour équiper et lancer ; le nouveau suit le GDD (A).

## Demandes

- **sf-01 (contrats)** :
  - un contrat pour le relais de la touche B (ex. délégué dans `USFEventsSubsystem`) ;
  - un contrat pour le FOV et la sensibilité, pour que sf-08 n'ait pas à connaître `ASFPlayerController`.
- **sf-03 (minage)** : géodes en `ISFGrabbable` (`CanBeGrabbed` = true), physique simulée, profil `SF_Ore` ; gisements en
  `ISFMineable`, bloquant le canal Visibility. La masse réelle du corps physique influe sur le lancer.
- **sf-04 (ascenseur)** : levier en `ISFInteractable`, bloquant Visibility. La pioche est un `ISFGrabbable` au profil
  `SF_Grabbable`, sans `ISFSellable` : la cabine ne doit ni la vendre ni la détruire.
- **sf-05 (boutique)** : parchemin en `ISFInteractable`. Les améliorations n'ont d'effet que si `GrantedUpgradeTag` et
  `GrantedUpgradeLevel` sont remplis ; `docs/balancing/DT_ShopItems.csv` n'a pas ces colonnes, vérifier `DT_ShopItems`.
- **sf-06 (construction)** : objets en `ISFGrabbable` ; brancher le mode de construction sur la touche B.
- **sf-07 (niveau)** : `BP_SFPickaxe` près du point de départ de la cave ; prévoir de ramener la pioche si elle tombe dans
  le gouffre.
- **sf-08 (UI)** : appeler `SetFieldOfView` / `SetMouseSensitivity` en Blueprint, conserver les valeurs (ex.
  `UGameUserSettings`) et les réappliquer à chaque niveau. `OnFocusChanged` permet d'afficher une invite si on en veut une
  (cibles `ISFInteractable` seulement, pas les objets saisissables ni la pioche).

## TODO-DESIGN

| Valeur | Où | Provisoire |
| --- | --- | --- |
| Dégâts de la pioche, niveaux 0 à 3 | `ASFPickaxe::DamageByUpgradeLevel` | 25 / 50 / 100 / 200 (sf-10) |
| Chance de brillance, niveaux 0 à 2 | `ASFPickaxe::ShinyChanceByUpgradeLevel` | 5 / 10 / 15 % (sf-10) |
| Intervalle entre deux coups, délai d'impact, portée | `ASFPickaxe` | 0,6 s ; 0,2 s ; 250 cm |
| Puissance de lancer, niveaux 0 à 2 | `USFGrabComponent::ThrowPowerByUpgradeLevel` | ×1 / ×1,35 / ×1,7 (sf-10) |
| Vitesse de lancer min / max, durée de charge | `USFGrabComponent` | 600 / 1800 cm/s ; 1 s |
| Effet de la masse sur le lancer | `ReferenceMass`, `MassInfluence` | 1 kg ; 0,25 |
| Distance de pose de la pioche lâchée | `ASFPickaxe::DropDistance` | 80 cm |
| Portée d'interaction et de prise | `USFInteractionComponent::InteractionRange` | 300 cm |
| Marche / sprint | `ASFCharacter` | 400 / 650 cm/s |
| Bornes du FOV et de la sensibilité | `ASFPlayerController` | 60 à 120° ; 0,1 à 5 |
