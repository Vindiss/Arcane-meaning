# SpellForge - installation du kit multi-agents dans le depot (a lancer UNE fois).
# Cree la branche agents/dev depuis main, copie CLAUDE.md, les agents, docs et scripts, puis commit.
. "$PSScriptRoot\config.ps1"
$Kit = Split-Path $PSScriptRoot -Parent

if (-not (Test-Path "$RepoPath\Spellforge.uproject")) { Write-Host "Spellforge.uproject introuvable dans $RepoPath. Corrige scripts\config.ps1." -ForegroundColor Red; exit 1 }
if (git -C $RepoPath status --porcelain) { Write-Host "Le depot contient des modifications non commitees. Commite-les ou range-les d'abord." -ForegroundColor Red; exit 1 }

# Branche d'integration
git -C $RepoPath show-ref --verify --quiet "refs/heads/$IntegrationBranch"
if ($LASTEXITCODE -ne 0) {
    git -C $RepoPath switch -c $IntegrationBranch main
} else {
    git -C $RepoPath switch $IntegrationBranch
}
if ($LASTEXITCODE -ne 0) { Write-Host "Impossible de passer sur $IntegrationBranch." -ForegroundColor Red; exit 1 }

# Copie des fichiers
Copy-Item "$Kit\CLAUDE.md" "$RepoPath\CLAUDE.md" -Force
New-Item -ItemType Directory -Force "$RepoPath\.claude\agents" | Out-Null
Copy-Item "$Kit\agents\*.md" "$RepoPath\.claude\agents\" -Force
New-Item -ItemType Directory -Force "$RepoPath\docs\reports", "$RepoPath\docs\balancing", "$RepoPath\scripts" | Out-Null
Copy-Item "$Kit\docs\*" "$RepoPath\docs\" -Recurse -Force
Copy-Item "$Kit\scripts\*.ps1" "$RepoPath\scripts\" -Force
Set-Content "$RepoPath\docs\reports\.gitkeep" ""
Set-Content "$RepoPath\docs\balancing\.gitkeep" ""

# .gitignore : fichiers locaux de Claude Code
$ignore = Get-Content "$RepoPath\.gitignore" -ErrorAction SilentlyContinue
foreach ($line in @(".claude/settings.local.json", ".claude/worktrees/")) {
    if ($ignore -notcontains $line) { Add-Content "$RepoPath\.gitignore" $line }
}

git -C $RepoPath add CLAUDE.md .claude/agents docs scripts .gitignore
git -C $RepoPath commit -m "[sf-00] Ajout du kit multi-agents (CLAUDE.md, agents, contrats, scripts)"
Write-Host ""
Write-Host "Kit installe sur la branche $IntegrationBranch." -ForegroundColor Green
Write-Host "Etape suivante : .\scripts\Lancer-Agent.ps1 -Agent 01-core -Tache contrats-phase0 (depuis $RepoPath)"
