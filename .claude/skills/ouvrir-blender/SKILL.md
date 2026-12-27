---
name: ouvrir-blender
description: Ouvre Blender 4.4 sur le PC pour générer ou retoucher les assets 3D de SpellForge. À utiliser quand il faut Blender ouvert ou que le serveur MCP Blender ne répond pas.
---

# Ouvrir Blender (SpellForge)

Blender attendu : `C:\Program Files\Blender Foundation\Blender 4.4\blender.exe`.

## Ouvrir

**Session locale (Claude Code sur le PC)**, depuis la racine du dépôt :

```bash
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/Ouvrir-Blender.ps1
```

Ajouter `-Fichier "chemin\vers\fichier.blend"` pour ouvrir un fichier précis.

**Session distante (Claude reliée au PC)** : pas de script (le shell distant est une VM Linux).
Utiliser le contrôle de l'ordinateur : demander l'accès à Blender, puis l'ouvrir
(`computer_request_access` puis `computer_open_application`).

## Vérifier

1. Si les outils MCP Blender sont présents, appeler `get_addon_status`.
2. En cas d'échec de connexion, dans Blender : vue 3D, touche `N`, onglet **MCP for Blender**,
   **Connect to MCP server**. Demander à l'utilisateur de le faire si on ne peut pas cliquer.
3. L'add-on est installé pour Blender 4.4, pas pour 4.5.

## Règles pour les assets

Suivre le brief du projet (`claude/environnements_10_etages_et_brief_blender.md`, section 5) :
inspecter la scène avant tout, travailler dans un nouveau fichier, ne rien écraser,
sortie dans `Documents/SpellForge_Assets/`, pas de service de génération payant.
