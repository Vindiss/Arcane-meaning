---
name: ouvrir-unreal
description: Ouvre le projet Unreal SpellForge (Unreal 5.7) sur le PC en passant par Spellforge.uproject. À utiliser quand l'éditeur doit être ouvert ou que le serveur MCP Unreal ne répond pas.
---

# Ouvrir le projet Unreal (SpellForge)

Projet : `%USERPROFILE%\Documents\GitHub\Arcane-meaning\Spellforge.uproject` (moteur 5.7).
Toujours passer par le `.uproject`, jamais ouvrir l'éditeur seul (UE 5.8 est aussi installé).

## Avant d'ouvrir

- Après un ajout de classe C++ ou un changement dans un `.h`, compiler éditeur fermé
  (`scripts/Compiler.ps1`) avant d'ouvrir.

## Ouvrir

**Session locale (Claude Code sur le PC)**, depuis la racine du dépôt :

```bash
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/Ouvrir-Unreal.ps1
```

Ajouter `-Projet "chemin\Spellforge.uproject"` pour ouvrir une autre copie du projet.

**Session distante (Claude reliée au PC)** : pas de script (le shell distant est une VM Linux).
Utiliser le contrôle de l'ordinateur : demander l'accès à l'Explorateur de fichiers,
saisir le chemin complet du `.uproject` dans la barre d'adresse, puis Entrée.

## Vérifier

1. Le premier chargement peut prendre plusieurs minutes.
2. Si Windows propose de reconstruire les modules, prévenir l'utilisateur avant d'accepter.
3. Si un serveur MCP Unreal est présent (`unreal-arcane`), faire une recherche simple
   pour confirmer que l'éditeur répond.
