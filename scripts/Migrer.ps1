# SpellForge - bascule les Blueprints sur le C++ (à lancer une seule fois, Unreal fermé, après Compiler.ps1).
. "$PSScriptRoot\config.ps1"
$Root = Split-Path $PSScriptRoot -Parent
$Editor = Join-Path $UEPath "Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
$Log = Join-Path $Root "Saved\SFMigration.log"

if (-not (Test-Path $Editor)) { Write-Host "Editeur introuvable : $Editor" -ForegroundColor Red; exit 1 }
if (Get-Process UnrealEditor -ErrorAction SilentlyContinue) {
    Write-Host "Ferme Unreal avant de lancer la migration." -ForegroundColor Red; exit 1
}
if ((git -C $Root branch --show-current) -ne "cpp/portage-main") {
    Write-Host "La migration doit se faire sur la branche cpp/portage-main." -ForegroundColor Red; exit 1
}
if (git -C $Root status --porcelain -- Content Config) {
    Write-Host "Des assets sont deja modifies (git status Content Config). Annule-les ou commite-les d'abord." -ForegroundColor Red; exit 1
}

# Recompile d'abord, pour ne jamais migrer avec une ancienne version du code.
& "$PSScriptRoot\Compiler.ps1"
if ($LASTEXITCODE -ne 0) { Write-Host "Compilation en echec : migration non lancee." -ForegroundColor Red; exit 1 }

& $Editor "$Root\Spellforge.uproject" -run=SFMigrate -unattended -nopause -nosplash "-abslog=$Log"
$Code = $LASTEXITCODE
Write-Host ""
Select-String -Path $Log -Pattern "LogSFMigrate" | ForEach-Object { $_.Line }
Write-Host ""
# Unreal renvoie 1 des qu'une ligne d'erreur est ecrite, meme si la migration est allee au bout.
$Saved = [bool](Select-String -Path $Log -Pattern "Migration termin.* 0 erreur" -Quiet)
if ($Code -eq 0) {
    Write-Host "MIGRATION REUSSIE. Ouvre Unreal et teste le jeu." -ForegroundColor Green
} elseif ($Saved) {
    Write-Host "MIGRATION ENREGISTREE, mais Unreal a signale une alerte (code $Code). Previens Claude avant de tester." -ForegroundColor Yellow
    $Code = 0
} else {
    Write-Host "MIGRATION EN ECHEC (code $Code). Journal : $Log" -ForegroundColor Red
    Write-Host "Pour revenir en arriere : git checkout -- Content" -ForegroundColor Yellow
}
exit $Code
