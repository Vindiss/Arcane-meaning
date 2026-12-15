# SpellForge - compile l'editeur du worktree courant en ligne de commande (sans ouvrir Unreal).
# Utilise par les agents : powershell.exe -ExecutionPolicy Bypass -File scripts/Compiler.ps1
. "$PSScriptRoot\config.ps1"
$Root = Split-Path $PSScriptRoot -Parent
$Bat = Join-Path $UEPath "Engine\Build\BatchFiles\Build.bat"
if (-not (Test-Path $Bat)) { Write-Host "Build.bat introuvable : $Bat. Corrige `$UEPath dans scripts\config.ps1." -ForegroundColor Red; exit 1 }
New-Item -ItemType Directory -Force "$Root\Saved" | Out-Null
& $Bat SpellforgeEditor Win64 Development "-Project=$Root\Spellforge.uproject" -WaitMutex | Tee-Object "$Root\Saved\Compile.log"
exit $LASTEXITCODE
