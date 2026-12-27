# SpellForge - ouvre Blender 4.4 (generation des assets).
# Usage : powershell.exe -ExecutionPolicy Bypass -File scripts/Ouvrir-Blender.ps1 [-Fichier chemin.blend]
param(
    # Optionnel : fichier .blend a ouvrir
    [string]$Fichier = "",
    # Executable de Blender (4.4 : version du projet, avec l'add-on MCP)
    [string]$BlenderExe = "C:\Program Files\Blender Foundation\Blender 4.4\blender.exe"
)

if (-not (Test-Path $BlenderExe)) { Write-Host "Blender introuvable : $BlenderExe"; exit 1 }
if ($Fichier -and -not (Test-Path $Fichier)) { Write-Host "Fichier introuvable : $Fichier"; exit 1 }

# Ne lance pas une seconde instance : elle se disputerait le port du serveur MCP
if (Get-Process blender -ErrorAction SilentlyContinue) {
    Write-Host "Blender est deja ouvert."
    exit 0
}

if ($Fichier) {
    Start-Process $BlenderExe -ArgumentList "`"$((Resolve-Path $Fichier).Path)`""
} else {
    Start-Process $BlenderExe
}
Write-Host "Blender lance."
