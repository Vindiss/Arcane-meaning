# Revue sf-09 : `agent/08-ui/hud-boutique`

Commit relu : `723e1c5`. Base : `agents/dev`.

## Verdict : **À corriger**

Trois écarts aux règles de `CLAUDE.md`, tous limités. Je n'ai pas relevé d'erreur de périmètre ou de contrat.

## Contrôles

| Point | Résultat |
| --- | --- |
| Périmètre | Conforme : `Public/UI/`, `Private/UI/`, `Content/40_UI/Localization/SFUI_en.po` et le rapport. Aucun `.uasset` ni `.umap` touché |
| Commentaires | Deux blocs incomplets (correction 3) |
| Préfixes SF | Conformes |
| Valeurs de design | Non conforme (corrections 1 et 2) |
| Cast et includes | Conformes : seuls `Core/` et `UI/` sont inclus ; le seul `Cast` vise `USFGameUserSettings`, classe de sf-08 |
| Contrats | Utilisés sans modification |
| Compilation | `Result: Succeeded` d'après la boucle ; non relancée, à sa demande |
| Tests | Deux tests (`Spellforge.UI.Settings`, `Spellforge.UI.Feedback`) pertinents ; **non exécutés** |
| Rapport de l'agent | Présent, avec « À faire dans l'éditeur » détaillé |

## Corrections attendues

Les chemins sont relatifs à `Source/Spellforge/`.

### 1. Bornes et valeurs par défaut des réglages écrites en constantes
- `Public/UI/SFGameUserSettings.h:129-135` : `MinMouseSensitivity`, `MaxMouseSensitivity`, `MinFieldOfView`, `MaxFieldOfView` et `DefaultFieldOfView` sont des `static constexpr`.
- `Public/UI/SFGameUserSettings.h:140` et `Private/UI/SFGameUserSettings.cpp:28` : sensibilité par défaut `1.f` écrite deux fois.
- Règle : sections 3 et 6 (valeur de design en `UPROPERTY` ou DataTable, avec `// TODO-DESIGN` si provisoire).
- Risque concret : `ASFPlayerController` (sf-02, sur `agents/dev`) expose les mêmes bornes en `UPROPERTY`. Si on les règle là-bas, les curseurs des options ne suivent pas.
- Attendu : des `UPROPERTY(Config, EditAnywhere, Category=…)` commentées, par exemple dans un `UDeveloperSettings` de sf-08, lues par les réglages et par l'écran d'options. Ne pas inclure la classe de sf-02. Adapter le test (`Private/UI/Tests/SFUITests.cpp:29-32`).

### 2. Valeurs de la brûlure impossibles à régler
- `Private/UI/SFFeedbackSubsystem.cpp:150` : le widget est créé avec `USFBurnOverlayWidget::StaticClass()`.
- `Public/UI/SFBurnOverlayWidget.h:23-45` : `BurnColor`, les opacités et les épaisseurs sont `EditAnywhere`, mais aucun Blueprint enfant ne peut être utilisé. Les valeurs `TODO-DESIGN` sont donc figées dans le code.
- Attendu : une classe configurable (par exemple `TSoftClassPtr<USFBurnOverlayWidget>` dans `USFFeedbackSettings`, avec la classe C++ par défaut), et l'étape correspondante dans « À faire dans l'éditeur ».

### 3. Commentaires de fonction incomplets (section 4)
- `Public/UI/SFMenuWidgetBase.h:19-20` : le constructeur n'a pas de `@param ObjectInitializer`.
- `Public/UI/SFBurnOverlayWidget.h:48-53` : `NativePaint` n'a aucun `@param` (7 paramètres).

## Remarques non bloquantes

Aucune correction exigée pour la fusion ; à trancher ou à vérifier en jeu.

- **Réduction des effets** : elle supprime entièrement la brûlure (`Private/UI/SFFeedbackSubsystem.cpp:71`). Le GDD §18.3 dit « limiter certains effets », et §6.5 fait de la brûlure le signal de contact avec la chaleur. À valider par le design.
- **Son d'extraction** (`Private/UI/SFFeedbackSubsystem.cpp:59`) : `PlaySoundAtLocation` n'atténue avec la distance que si l'asset a des réglages d'atténuation (non vérifié). Sans eux, les foreuses s'entendraient partout.
- **Mix audio** (`Private/UI/SFGameUserSettings.cpp:101`) : `PushSoundMixModifier` est rappelé à chaque mouvement de curseur, sans `Pop`. Un seul `Push` par monde suffirait.
- **Volume SFX** : il n'agit que sur la classe `Master` et ses enfants. Vérifier en jeu qu'il baisse bien les sons des autres Blueprints.
- **Fenêtre de vente** (`Private/UI/SFFeedbackSubsystem.cpp:89`) : `0.1` écrit en dur. C'est un seuil technique ; une constante nommée serait plus lisible.
- **Options** : les réglages ne sont enregistrés que par `Close` (`Private/UI/SFOptionsWidget.cpp:61-69`). Quitter le jeu avec l'écran ouvert les perd.
- **Menu pause** : sf-02 conserve dans `BP_SFPlayerController` la création du menu pause. Vérifier en jeu que ses nœuds (pause, souris, mode de saisie) ne contredisent pas `Resume`.
- **Réglage projet** : sans `Game User Settings Class` (étape 1 du rapport), l'écran d'options n'a aucun effet. À faire dès la fusion.
- **Critère de fin** : comme le dit le rapport, rien n'a été essayé en jeu.

VERDICT: A_CORRIGER
