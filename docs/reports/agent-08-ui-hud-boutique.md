# Rapport sf-08-ui : HUD, menus, options, feedback et localisation

Branche : `agent/08-ui/hud-boutique`. Aucune interface de boutique dans cette tâche (la boutique est physique).

- **Compilation** : `Result: Succeeded` (`scripts/Compiler.ps1`).
- **Tests** : 2 tests compilés, **aucun exécuté** (lancement de l'éditeur interdit). Rien n'a été essayé en jeu.
- **Critère de fin** : le code est écrit, mais il n'est pas atteint tant que les étapes « À faire dans l'éditeur » ne sont pas faites.

## Ce qui change

Code dans `Public/UI/` et `Private/UI/`, traduction anglaise dans `Content/40_UI/Localization/SFUI_en.po`.

| Classe | Rôle | Fonctions principales |
| --- | --- | --- |
| `USFHUDWidget` | Argent, tremblement et gain cumulé à chaque vente | Event `OnSaleFeedback` (lumière de vente) |
| `USFMenuWidgetBase` | Souris, ouverture des options, textes | `OpenOptions` |
| `USFMainMenuWidget` | Lancer, Options, Quitter | coupe la sauvegarde auto dans le menu |
| `USFPauseMenuWidget` | Reprendre, Options, Sauvegarder, Menu principal | `Resume` ; si la sauvegarde échoue, un second clic quitte quand même |
| `USFOptionsWidget` | Sensibilité, FOV, musique, SFX, langue, qualité, réduction des effets | mise en page construite en C++ sans Blueprint |
| `USFGameUserSettings` | Réglages persistants (FOV 90) | `Get SF Game User Settings`, délégué `OnSettingsChanged` |
| `USFFeedbackSubsystem` | Sons et brûlure | `PlayCue`, `PlayCueAtLocation`, `SetBurnLevel` |
| `USFFeedbackSettings` | Sons, classes sonores, classe du widget de brûlure (Project Settings > Game > SpellForge Feedback) | |
| `USFOptionsSettings` | Bornes et valeurs par défaut des options (Project Settings > Game > SpellForge Options) | |
| `USFBurnOverlayWidget` | Voile de brûlure dessiné en C++ | `SetBurnLevel` |
| `SFUIText` | String Table `SFUI` (source française) | `Get`, `FormatMoney`, `FormatGain` |

Écarts avec le plan validé :
- String Table déclarée en C++ (`LOCTABLE_*`) au lieu d'un CSV : lue par « Gather Text », rien à ajouter au packaging.
- Langue et qualité : boutons à bascule au lieu de listes déroulantes. Les listes et les dégradés Slate exigent le module
  `SlateCore`, absent de `Spellforge.Build.cs` (sf-01).
- Volume SFX : le mix est créé à l'exécution, aucun `SoundMix` à fabriquer.
- Brûlure : la réduction des effets la **supprime** entièrement. Elle coupe aussi le tremblement et la lumière de vente.

### Qui joue quel son

| Son | Joué par |
| --- | --- |
| Frappe `pickaxe-blow` | `BP_SFPickaxe` (inchangé) |
| Foreuse `SFX_Rbx_DrillLoop` | `BP_SFDrill` (inchangé) |
| Extraction `SFX_Rbx_Pop` | `USFFeedbackSubsystem` (`OnOreMined`) |
| Vente `money` | `USFFeedbackSubsystem` (`OnOreSold`), un son par lot |
| Ascenseur `move_asc` | `USFFeedbackSubsystem` (`OnElevatorStateChanged`) : **ne pas** l'ajouter dans `BP_SFElevator` |
| Prise `SFX_Rbx_Pickup` | `USFFeedbackSubsystem`, après le câblage ci-dessous |
| Placement `boulder-impact` | prêt ; `BP_BuildBase` référence déjà ce son, à brancher avec sf-06 |

## Contrats utilisés

`USFEconomySubsystem` (`GetMoney`, `OnMoneyChanged`), `USFEventsSubsystem` (`OnOreMined`, `OnOreSold`,
`OnElevatorStateChanged`), `USFSaveSubsystem` (`SaveGame`, `SetAutoSaveEnabled`). `USFProgressionSubsystem` n'est pas utilisé.

## À faire dans l'éditeur

Ajouter un nœud **Comment** à chaque événement Blueprint créé.

### 1. Réglages projet (indispensable)
1. Project Settings > Engine > General Settings > **Game User Settings Class** = `SFGameUserSettings`, puis redémarrer
   l'éditeur. Sans cela, les options ne s'appliquent pas (un avertissement est écrit dans le log).

### 2. `WBP_HUDPlayer`
1. Supprimer les nœuds restants : événement `ComboCount`, `OnComboStarted/Changed/Finished`, `Get Actor Of Class`
   (`BP_Ascenseur`), mise à jour de l'argent par `BP_GameInstance`. Supprimer les textes de combo.
2. Class Settings > Parent Class > **SFHUDWidget**.
3. Renommer `Count-Money_T` en `MoneyText` et supprimer son bind.
4. Ajouter un TextBlock `GainText` près de l'argent. Facultatif : un conteneur `MoneyContainer` à faire trembler.
5. Facultatif : implémenter `On Sale Feedback` (lumière de vente).

### 3. `WBP_Menu`
1. Supprimer les événements de clic existants, puis parent **SFMainMenuWidget**.
2. Renommer `Play_B` en `PlayButton`, `Quit_B` en `QuitButton`, `Play_T` en `PlayLabel`, `Quit_T` en `QuitLabel`.
3. Ajouter un bouton `OptionsButton` contenant un TextBlock `OptionsLabel`.

### 4. `WBP_MenuPause`
1. Supprimer tous les événements de clic, le bouton `Clear_Minerai` et le bouton « Quitter ». Parent **SFPauseMenuWidget**.
2. Nommer les boutons `ResumeButton`, `OptionsButton`, `SaveButton`, `MainMenuButton`, leurs textes `ResumeLabel`,
   `OptionsLabel`, `SaveLabel`, `MainMenuLabel`, et ajouter un TextBlock `StatusText`.

Les options n'ont besoin d'aucun Blueprint. Pour les habiller : enfant de `SFOptionsWidget` dans `Content/40_UI/`
(mêmes noms que dans `SFOptionsWidget.h`), puis `Options Widget Class` sur les deux menus.

### 5. `BP_SFPlayerController` (FOV et sensibilité)
1. `BeginPlay` > `Get SF Game User Settings` (vérifier avec `Is Valid`) > `Set Field Of View` (`Get Field Of View`) puis
   `Set Mouse Sensitivity` (`Get Mouse Sensitivity`).
2. Depuis le même objet, `Bind Event to On Settings Changed` et refaire ces deux appels.

### 6. `BP_SFCharacter` (son de prise)
`BeginPlay` > `Get Grab Component` > `Bind Event to On Object Grabbed` > `Get SFFeedbackSubsystem` > `Play Cue` (`Grab`).

### 7. Sources de chaleur (quand le feu de camp existera)
Au début du contact : `Set Burn Level (Contact)` ; en marchant dessus : `Standing` ; à la sortie : `None`.

### 8. Musique
Créer une `SoundClass` `SC_SF_Music` **sans parent** dans `Content/60_Audio/SF/`, la choisir dans Project Settings >
Game > SpellForge Feedback > `Music Sound Class`, et l'assigner aux futures musiques.

### 9. Réglage de la brûlure (facultatif)
1. Créer un Blueprint `WBP_SFBurnOverlay`, parent `SFBurnOverlayWidget`, dans `Content/40_UI/`.
2. Régler `Burn Color`, `Contact Opacity`, `Standing Opacity`, `Contact Thickness`, `Standing Thickness`.
3. Project Settings > Game > SpellForge Feedback > `Burn Overlay Class` = ce Blueprint, puis committer
   `Config/DefaultGame.ini`. Ajouter `/Game/40_UI` aux dossiers à toujours cuire.

### 10. Traduction et packaging
1. Tools > Localization Dashboard, cible `Game` : culture native **fr**, ajouter **en**, cocher « Gather From Text Files »
   sur `Source/`, puis Gather.
2. Export Text, reporter les `msgstr` de `Content/40_UI/Localization/SFUI_en.po` dans
   `Content/Localization/Game/en/Game.po`, puis Import Text et Compile Text.
3. Packaging : ajouter `fr` aux langues empaquetées ; ajouter `/Game/Asset/Audio` et `/Game/Asset/Sound` à
   « Additional Asset Directories to Cook » (les sons sont référencés depuis le C++).
4. À vérifier au passage : `MapsToCook` pointe vers `/Game/LVL/`, alors que les cartes sont dans
   `/Game/70_environment/LVL/`.

## Comment tester en jeu

**Tests automatiques** : Automation, filtre `Spellforge.UI` (`Settings`, `Feedback`).

**Manuel** (après les étapes 1 à 6, en **Standalone** pour la langue) :
1. Menu principal : Options s'ouvre et Retour revient au menu. Lancer charge `LVL_Mine-L0`.
2. Le HUD affiche le solde. Extraire une géode : son d'extraction. La prendre : son de prise.
3. Vendre deux géodes : un son, un tremblement, un seul « +N $ » égal à la somme, solde à jour.
4. Pause : le jeu s'arrête. Sauvegarder affiche « Partie sauvegardée ». Reprendre rend la souris au jeu.
5. Menu principal puis Lancer : le solde est conservé.
6. Options : FOV à 90 au premier lancement ; changer FOV, sensibilité, volume SFX (la pioche baisse aussi), qualité,
   langue. Relancer le jeu : les réglages sont conservés.
7. Brûlure : appeler `Set Burn Level` depuis le Level Blueprint (`Contact`, `Standing`, `None`), puis cocher
   « Réduction des effets » : le voile disparaît.

## Revue QA, passe 1

| Correction | Traitement |
| --- | --- |
| 1. Bornes et défauts en constantes | Déplacés dans `USFOptionsSettings` (`UPROPERTY(Config)`), lus par les réglages, l'écran d'options et le test |
| 2. Brûlure impossible à régler | `USFFeedbackSettings::BurnOverlayClass`, classe C++ par défaut (étape 9) |
| 3. Commentaires incomplets | `@param` ajoutés au constructeur de `USFMenuWidgetBase` et à `NativePaint` |

Remarques non bloquantes, **non traitées** : `PushSoundMixModifier` rappelé à chaque mouvement de curseur ; options
perdues si le jeu est quitté écran ouvert ; fenêtre de vente `0.1` en dur ; atténuation du son d'extraction, portée du
volume SFX et cohabitation avec le menu pause de `BP_SFPlayerController` à vérifier en jeu. La suppression totale de la
brûlure par « réduction des effets » reste à valider par le design.

## Limites connues

- Une seule intensité de brûlure à la fois : avec deux sources qui se chevauchent, le dernier appel gagne.
- La langue ne change pas en PIE (cela traduirait l'éditeur).
- Les bornes du FOV et de la sensibilité existent en double : `USFOptionsSettings` et `ASFPlayerController` (sf-02).
  Les modifier aux deux endroits, en attendant un contrat.
- Aucune musique n'existe dans le projet.

## Demandes

- **sf-01** : délégués dans `USFEventsSubsystem` pour la prise d'un objet, le placement d'une construction et la chaleur
  subie ; un contrat pour le FOV et la sensibilité ; `Slate` et `SlateCore` dans `Spellforge.Build.cs` si d'autres
  widgets C++ en ont besoin.
- **sf-04** : ne pas ajouter les sons `move_asc` et `money` dans `BP_SFElevator`.
- **sf-06** : appeler `PlayCueAtLocation(Placement)` à la pose et retirer le son équivalent de la construction.

## TODO-DESIGN

| Valeur | Où | Provisoire |
| --- | --- | --- |
| Tremblement : durée, amplitude | `USFHUDWidget` | 0,4 s ; 8 px |
| Gain : durée, montée | `USFHUDWidget` | 2 s ; 30 px |
| Brûlure : opacité, épaisseur (contact / dessus) | `USFBurnOverlayWidget` | 0,3 / 0,75 ; 12 % / 25 % |
| Bornes du FOV et de la sensibilité | `USFOptionsSettings` | 60 à 120° ; 0,1 à 5 |
| Sensibilité et volumes par défaut | `USFOptionsSettings` | 1 ; 100 % |
| Langue par défaut | `USFOptionsSettings` | français |
| Choix des sons d'extraction et de prise | `USFFeedbackSettings` | `SFX_Rbx_Pop`, `SFX_Rbx_Pickup` |
