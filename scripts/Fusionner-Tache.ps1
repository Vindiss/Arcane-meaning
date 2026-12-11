# SpellForge - fusionne une branche de tache relue dans agents/dev (lance par l'humain).
# Exemple : .\scripts\Fusionner-Tache.ps1 -Branche agent/03-minage/reserve-gisement
param([Parameter(Mandatory = $true)][string]$Branche)
. "$PSScriptRoot\config.ps1"

if (Get-Process UnrealEditor -ErrorAction SilentlyContinue) {
    Write-Host "Ferme l'editeur Unreal avant de fusionner (il verrouille des fichiers)." -ForegroundColor Yellow; exit 1
}
if (git -C $RepoPath status --porcelain) { Write-Host "Le depot principal contient des modifications non commitees." -ForegroundColor Red; exit 1 }

git -C $RepoPath switch $IntegrationBranch
git -C $RepoPath merge --no-ff $Branche -m "Fusion de $Branche dans $IntegrationBranch"
if ($LASTEXITCODE -ne 0) { Write-Host "Conflit : regle-le ou annule avec 'git merge --abort'." -ForegroundColor Red; exit 1 }

Write-Host ""
Write-Host "Fusionne dans $IntegrationBranch." -ForegroundColor Green
Write-Host "1. Ouvre Spellforge.uproject (Unreal recompile le C++)."
Write-Host "2. Fais la section 'A faire dans l'editeur' du rapport docs\reports\ de la tache, puis commit."
Write-Host "3. Teste. Quand tu es satisfait : git switch main ; git merge agents/dev"
