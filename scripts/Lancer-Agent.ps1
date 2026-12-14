# SpellForge - lance un agent dans son propre worktree, sur une nouvelle branche de tache.
# La boucle QA automatique (scripts/Boucle-QA.ps1) est activee pour la session.
# Exemple : .\scripts\Lancer-Agent.ps1 -Agent 03-minage -Tache reserve-gisement
# Reprendre la derniere conversation d'une tache : ajouter -Reprendre
param(
    [Parameter(Mandatory = $true)]
    [ValidateSet("01-core", "02-joueur", "03-minage", "04-ascenseur", "05-boutique", "06-construction", "07-level", "08-ui", "10-equilibrage")]
    [string]$Agent,

    [Parameter(Mandatory = $true)]
    [string]$Tache,

    # Optionnel : premier message envoye a l'agent (sinon tu le tapes dans la session)
    [string]$Message = "",

    # Optionnel : reprend la derniere conversation du worktree
    [switch]$Reprendre,

    # Optionnel : desactive la boucle QA pour cette session
    [switch]$SansQA
)
. "$PSScriptRoot\config.ps1"

<#
 Ecrit le fichier de reglages qui branche Boucle-QA.ps1 sur le hook "Stop" de Claude Code.
 Retourne le chemin du fichier. Delai accorde au hook : 1 heure (compilation + revue).
#>
function New-ReglagesQA {
    $Hook = @{
        type          = "command"
        command       = "powershell.exe"
        args          = @("-NoProfile", "-ExecutionPolicy", "Bypass", "-File", "$PSScriptRoot\Boucle-QA.ps1")
        timeout       = 3600
        statusMessage = "Boucle QA : compilation et revue en cours"
    }
    $Reglages = @{ hooks = @{ Stop = @(@{ hooks = @($Hook) }) } }
    $Chemin = Join-Path $env:TEMP "sf-hooks-qa.json"
    [System.IO.File]::WriteAllText($Chemin, ($Reglages | ConvertTo-Json -Depth 10))
    return $Chemin
}

$Branch = "agent/$Agent/$Tache"
$Dir = Join-Path $WorktreesRoot "sf-$Agent"

if (-not (Test-Path $Dir)) {
    # Premier lancement de cet agent : creation du worktree et de la branche depuis agents/dev
    New-Item -ItemType Directory -Force $WorktreesRoot | Out-Null
    git -C $RepoPath worktree add -b $Branch $Dir $IntegrationBranch
    if ($LASTEXITCODE -ne 0) { Write-Host "Creation du worktree impossible." -ForegroundColor Red; exit 1 }
} elseif (-not ($Reprendre -and (git -C $Dir branch --show-current) -eq $Branch)) {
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

$Options = @("--agent", "sf-$Agent")
if (-not $SansQA) { $Options += @("--settings", (New-ReglagesQA)) }
if ($Reprendre) { $Options += "--continue" }
if ($Message) { $Options += $Message }

Write-Host ""
Write-Host "Agent sf-$Agent | branche $Branch | dossier $Dir" -ForegroundColor Green
if (-not $SansQA) { Write-Host "Boucle QA automatique activee." -ForegroundColor Green }
$Host.UI.RawUI.WindowTitle = "sf-$Agent - $Tache"
Set-Location $Dir
& claude @Options
