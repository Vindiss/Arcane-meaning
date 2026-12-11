# Revue QA : agent/02-joueur/interaction-grab

- Commit relu : `7547ef4`, comparé à `agents/dev` (`6c90c57`)
- Date : 11/12/2026
- **Verdict : Fusionnable**, sous réserve d'exécuter les 4 tests `Spellforge.Player` dans l'éditeur avant la fusion

Aucun écart bloquant. La revue repose sur la lecture du code et de quelques sources du moteur UE 5.7, et sur la
compilation. **Aucun test ni scénario en jeu n'a été exécuté** (lancement de l'éditeur interdit).

Les chemins `Private/…` et `Public/…` sont relatifs à `Source/Spellforge/`.

## Condition avant fusion

Ouvrir Tools > Session Frontend > Automation, filtrer `Spellforge.Player` et lancer les 4 tests
(`Stats`, `Grab`, `Interaction`, `Pickaxe`). Ni l'agent ni la QA ne les ont exécutés. À la lecture, je n'ai pas
trouvé de raison d'échec.

## Vérifications

| Point | Résultat |
| --- | --- |
| Périmètre | Conforme : 15 fichiers dans `Public/Player/` et `Private/Player/`, plus le rapport de l'agent. Aucun asset ni fichier de configuration |
| Commentaires | Conforme pour les délégués, événements Blueprint, handlers et `UPROPERTY` exposées. Trois fonctions de test sans phrase de rôle (m3) |
| Préfixes SF | Conforme |
| Valeurs de design | Exposées en `UPROPERTY`, valeurs provisoires marquées et listées dans le rapport. Une marge en dur (m4) |
| Dépendances | Conforme : les `Cast` et includes visent uniquement des classes du moteur ou de sf-02 |
| Contrats | Utilisés sans modification |
| Compilation | `Result: Succeeded` après recompilation forcée des sources `Player` (horodatage modifié, contenu intact). Aucun avertissement sur ces fichiers |
| Tests | Présents et pertinents, non exécutés. Trous de couverture en m5 |
| Rapport de l'agent | Présent, avec « À faire dans l'éditeur » |
| Noms entre branches | Aucune classe, namespace ni test en double avec `agent/03-minage/gisement-charbon` et `agent/04-ascenseur/levier-ascenseur` (recherche par nom, fusion et compilation combinées non faites) |
| Contrôles (GDD §6.2) | Conformes : LMB, RMB, A bref et maintenu, B |
| Assets cités par le rapport | `SM_Fantasy_Iron_Pickaxe`, `BPCS_ThrowCharge`, `pickaxe-blow` existent. Les Blueprints listés comme référençant `BP_FirstPersonCharacter` le référencent bien |

## Écarts (aucun bloquant)

### m1. Les annulations d'entrée ne se déclenchent pas avec la configuration actuelle

- `Private/Player/SFPlayerController.cpp:146` et `:150` lient `Canceled` à `CancelGrabInput` et `CancelReleaseInput`.
- Les actions n'ont pas de trigger explicite. Dans `EnhancedPlayerInput.cpp` (`GetTriggerStateChangeEvent`),
  `Canceled` ne vient que de l'état `Ongoing`. Une touche tenue passe directement à `Triggered`, donc son
  interruption donne `Completed`.
- Conséquence probable (non testée) : si une interface vide les touches pendant qu'A est maintenu depuis plus de
  0,2 s, l'objet est **lancé**. De même, un appui sur RMB très bref interrompu déclenche une interaction.
- Les commentaires de `Public/Player/SFCharacter.h:71` et `:80` (« menu ouvert… », « annule la charge sans rien
  lâcher ») décrivent donc un comportement que le jeu n'a pas.
- À vérifier avec le menu pause et le parchemin de boutique. Correction possible : annuler explicitement à
  l'ouverture d'une interface.

### m2. Pioche saisie par un porteur qui n'est pas un `ASFCharacter`

`Private/Player/SFPickaxe.cpp:29-33` ignore la prise, mais `Private/Player/SFGrabComponent.cpp:25-34` considère la
pioche comme tenue. `USFGrabComponent` est ajoutable à n'importe quel acteur depuis un Blueprint
(`BlueprintSpawnableComponent`). Sans effet avec le personnage prévu.

### m3. Commentaires de test incomplets

`Private/Player/Tests/SFPlayerTestActors.h:24-27`, `:68-71` et `:73-77` : `@return` sans phrase de rôle
(CLAUDE.md section 4).

### m4. Marge en dur

`Private/Player/SFPickaxe.cpp:70` : recul de `20.f` cm devant un mur à la pose de la pioche. C'est un réglage
technique plus que de design, mais il dépend de la taille du mesh.

### m5. Comportements non couverts par les tests

- `StartGrabInput` / `StopGrabInput` : appui bref contre rotation, interaction avec un objet ou la pioche en main
  (`Private/Player/SFCharacter.cpp:90-122`).
- Rupture de la prise par éloignement (`Private/Player/SFGrabComponent.cpp:207-213`) ou perte de la physique.
- Bornes du FOV et de la sensibilité (`Private/Player/SFPlayerController.cpp:15-24`).

Les scénarios manuels 7, 10 et 11 du rapport de l'agent couvrent en partie ces points.

## À confirmer par l'humain

**Pioche au départ.** Le GDD (§7, « La pioche ») dit que le joueur dispose d'une pioche dès le début. La branche le
fait commencer les mains vides, avec la pioche à ramasser. Le rapport de l'agent présente cela comme une décision de
l'humain, mais elle ne figure pas dans la section 2 de `CLAUDE.md`. Si elle est confirmée, l'orchestrateur devrait
l'y ajouter.

## À surveiller en jeu

Points que la lecture du code ne permet pas de trancher :

- Lâcher un objet en regardant à ses pieds : la collision avec le joueur est rétablie immédiatement
  (`Private/Player/SFGrabComponent.cpp:263`). Vérifier que le joueur n'est pas éjecté en cas de chevauchement.
- Lâcher la pioche contre un mur ou en regardant le sol : vérifier qu'elle ne traverse pas le décor (le mesh peut
  dépasser la marge de m4).
