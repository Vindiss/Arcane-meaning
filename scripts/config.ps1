# SpellForge - configuration commune des scripts agents.
# Corrige ces chemins si ton installation est differente.

# Dossier du depot Git du projet (celui qui contient Spellforge.uproject)
$RepoPath = "$env:USERPROFILE\Documents\GitHub\Arcane-meaning"

# Dossier ou seront crees les worktrees des agents (un sous-dossier par agent)
$WorktreesRoot = "$env:USERPROFILE\Documents\GitHub\SF-worktrees"

# Dossier d'installation d'Unreal Engine 5.7 (celui qui contient le dossier Engine)
$UEPath = "C:\Program Files\Epic Games\UE_5.7"

# Branche d'integration des agents, derivee de main
$IntegrationBranch = "agents/dev"
