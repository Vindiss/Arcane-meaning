# SpellForge - lance un agent dans son propre worktree, sur une nouvelle branche de tache.
# Exemple : .\scripts\Lancer-Agent.ps1 -Agent 03-minage -Tache reserve-gisement
param(
    [Parameter(Mandatory = $true)]
    [ValidateSet("01-core", "02-joueur", "03-minage", "04-ascenseur", "05-boutique", "06-construction", "07-level", "08-ui", "10-equilibrage")]
    [string]$Agent,

    [Parameter(Mandatory = $true)]
    [string]$Tache,

    # Optionnel : premier message envoye a l'agent (sinon tu le tapes dans la session)
    [string]$Message = ""
)
. "$PSScriptRoot\config.ps1"

$Branch = "agent/$Agent/$Tache"
$Dir = Join-Path $WorktreesRoot "sf-$Agent"

if (-not (Test-Path $Dir)) {
    # Premier lancement de cet agent : creation du worktree et de la branche depuis agents/dev
    New-Item -ItemType Directory -Force $WorktreesRoot | Out-Null
    git -C $RepoPath worktree add -b $Branch $Dir $IntegrationBranch
    if ($LASTEXITCODE -ne 0) { Write-Host "Creation du worktree impossible." -ForegroundColor Red; exit 1 }
} else {
    # Worktree deja present : on refuse s'il reste du travail non commite
    if (git -C $Dir status --porcelain) {
        Write-Host "Le worktree $Dir contient des modifications non commitees. Termine la tache en cours d'abord." -ForegroundColor Red
        exit 1
    }
    git -C $RepoPath show-ref --verify --quiet "refs/heads/$Branch"
    if ($LASTEXITCODE -eq 0) {
        git -C $Dir switch $Branch            # reprise d'une tache existante
    } else {
        git -C $Dir switch -c $Branch $IntegrationBranch   # nouvelle tache depuis le dernier agents/dev
    }
    if ($LASTEXITCODE -ne 0) { Write-Host "Changement de branche impossible." -ForegroundColor Red; exit 1 }
}

Write-Host ""
Write-Host "Agent sf-$Agent | branche $Branch | dossier $Dir" -ForegroundColor Green
$Host.UI.RawUI.WindowTitle = "sf-$Agent - $Tache"
Set-Location $Dir
if ($Message) { claude --agent "sf-$Agent" $Message } else { claude --agent "sf-$Agent" }
