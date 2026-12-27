# SpellForge - ouvre le projet dans Unreal en passant par le .uproject.
# Usage : powershell.exe -ExecutionPolicy Bypass -File scripts/Ouvrir-Unreal.ps1 [-Projet chemin.uproject]
param(
    # Optionnel : autre .uproject (par exemple celui d'un worktree)
    [string]$Projet = ""
)
. "$PSScriptRoot\config.ps1"

if (-not $Projet) { $Projet = Join-Path $RepoPath "Spellforge.uproject" }
if (-not (Test-Path $Projet)) { Write-Host "Projet introuvable : $Projet"; exit 1 }
$Projet = (Resolve-Path $Projet).Path

# Ne rouvre pas un projet deja charge dans un editeur
$DejaOuvert = Get-CimInstance Win32_Process | Where-Object {
    $_.Name -eq "UnrealEditor.exe" -and $_.CommandLine -and
    $_.CommandLine.Replace("/", "\").Contains($Projet)
}
if ($DejaOuvert) { Write-Host "Le projet est deja ouvert : $Projet"; exit 0 }

# Ouverture par association de fichier : Windows choisit le moteur indique dans le .uproject (5.7)
Start-Process $Projet
Write-Host "Ouverture demandee : $Projet"
