# SpellForge - boucle automatique agent <-> QA.
# Lance par Claude Code (hook "Stop") a chaque fois qu'un agent rend la main. Tu ne le lances pas toi-meme.
#   1. L'agent annonce "Tache terminee" : le script compile puis lance le QA (sf-09-qa).
#   2. Verdict "A corriger" : les corrections sont renvoyees dans la fenetre de l'agent, qui reprend.
#   3. Verdict "Fusionnable" ou limite de passes atteinte : la main te revient. Rien n'est fusionne.
# Sortie standard : uniquement le JSON attendu par Claude Code (ne jamais ajouter de Write-Host ici).

$MaxPasses = 3          # nombre maximum de passes (compilation + QA) avant de te rendre la main
$MaxRappels = 2         # nombre maximum de rappels "commit / rapport manquant"
$QaSansUnity = $true    # compile aussi avec -DisableUnity (detecte les #include oublies)

$ErrorActionPreference = "Continue"
[Console]::OutputEncoding = New-Object System.Text.UTF8Encoding($false)
. "$PSScriptRoot\config.ps1"

<#
 Rend la main a l'utilisateur en affichant un message dans la fenetre de l'agent, puis quitte.
 $Message : texte affiche.
#>
function Stop-Boucle([string]$Message) {
    [Console]::Out.Write((@{ systemMessage = "[Boucle QA] $Message" } | ConvertTo-Json -Compress))
    exit 0
}

<#
 Empeche l'agent de s'arreter et lui envoie une consigne, puis quitte.
 $Consigne : texte recu par l'agent.
#>
function Send-Agent([string]$Consigne) {
    [Console]::Out.Write((@{ decision = "block"; reason = "[Boucle QA] $Consigne" } | ConvertTo-Json -Compress))
    exit 0
}

<#
 Enregistre l'avancement de la boucle (passes, dernier commit relu, verdict) dans le dossier Git du worktree.
 $Etat : objet a sauvegarder ; $Chemin : fichier de destination.
#>
function Save-Etat($Etat, [string]$Chemin) {
    $Etat | ConvertTo-Json | Set-Content -Path $Chemin -Encoding UTF8
}

<#
 Compile le worktree. Retourne $null si tout passe, sinon les dernieres lignes d'erreur.
 $Racine : dossier du worktree.
#>
function Test-Compilation([string]$Racine) {
    $Sortie = & powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$Racine\scripts\Compiler.ps1" 2>&1
    if ($LASTEXITCODE -eq 0 -and $QaSansUnity) {
        $Bat = Join-Path $UEPath "Engine\Build\BatchFiles\Build.bat"
        $Sortie = & $Bat SpellforgeEditor Win64 Development "-Project=$Racine\Spellforge.uproject" -WaitMutex -DisableUnity 2>&1
    }
    if ($LASTEXITCODE -eq 0) { return $null }
    $Erreurs = @($Sortie | ForEach-Object { "$_" } | Where-Object { $_ -match "error" } | Select-Object -First 30)
    if ($Erreurs.Count -eq 0) { $Erreurs = @($Sortie | ForEach-Object { "$_" } | Select-Object -Last 30) }
    return ($Erreurs -join "`n")
}

<#
 Lance l'agent QA sans interaction sur la branche et retourne le verdict : FUSIONNABLE, A_CORRIGER ou $null.
 $Branche : branche a relire ; $Rapport : chemin relatif du rapport de revue ; $Journal : sortie brute du QA.
#>
function Invoke-Qa([string]$Branche, [string]$Rapport, [string]$Journal) {
    $Debut = Get-Date
    $Consigne = "Relis la branche $Branche (deja extraite dans le dossier courant) et ecris ta revue dans $Rapport. " +
        "La compilation vient d'etre lancee par la boucle et a reussi : ne la relance pas. " +
        "Liste chaque correction attendue avec fichier et ligne. " +
        "La toute derniere ligne du rapport doit etre exactement VERDICT: FUSIONNABLE ou VERDICT: A_CORRIGER."
    $Outils = "Read,Grep,Glob,Write,Bash(git diff:*),Bash(git log:*),Bash(git show:*),Bash(git status:*)"
    & claude -p $Consigne --agent "sf-09-qa" --allowedTools $Outils 2>&1 | ForEach-Object { "$_" } | Set-Content -Path $Journal -Encoding UTF8

    # Un rapport plus ancien que ce lancement ne compte pas
    if (-not (Test-Path $Rapport) -or (Get-Item $Rapport).LastWriteTime -lt $Debut) { return $null }
    $Lignes = @(Get-Content -Path $Rapport -Encoding UTF8 | Where-Object { $_.Trim() })
    if ($Lignes[-1] -match "VERDICT\s*:\s*(FUSIONNABLE|A_CORRIGER)") { return $Matches[1] }
    return $null
}

try {
    $Entree = [Console]::In.ReadToEnd() | ConvertFrom-Json

    # Ne reagit qu'a l'annonce de fin de tache ("Tache terminee", avec ou sans accents)
    if ($Entree.last_assistant_message -notmatch "che\s+termin") { exit 0 }

    Set-Location $Entree.cwd
    $Racine = git rev-parse --show-toplevel
    Set-Location $Racine
    $Branche = git branch --show-current
    if ($Branche -notmatch "^agent/") { exit 0 }

    $Nom = $Branche -replace "/", "-"
    $RapportAgent = "docs/reports/$Nom.md"
    $Rapport = "docs/reports/revue-$Nom.md"
    $DossierGit = git rev-parse --absolute-git-dir
    $FichierEtat = Join-Path $DossierGit "sf-qa-etat.json"
    $Journal = Join-Path $DossierGit "sf-qa-journal.txt"

    $Etat = $null
    if (Test-Path $FichierEtat) { $Etat = Get-Content $FichierEtat -Raw | ConvertFrom-Json }
    if (-not $Etat -or $Etat.Branche -ne $Branche) {
        $Etat = [pscustomobject]@{ Branche = $Branche; Passes = 0; Rappels = 0; Commit = ""; Verdict = "" }
    }

    # La tache doit etre commitee et documentee avant la revue
    $Modifs = @(git status --porcelain -uall | Where-Object { $_ -notmatch "docs/reports/revue-" })
    $NbCommits = [int](git rev-list --count "$IntegrationBranch..HEAD")
    if ($Modifs.Count -gt 0 -or $NbCommits -eq 0 -or -not (Test-Path $RapportAgent)) {
        if ($Etat.Rappels -ge $MaxRappels) { Stop-Boucle "La tache n'est toujours pas prete (commit ou rapport manquant). A toi de regarder." }
        $Etat.Rappels++
        Save-Etat $Etat $FichierEtat
        Send-Agent "La tache n'est pas prete pour la revue. Commite tout ton travail, verifie que $RapportAgent existe, puis annonce de nouveau 'Tache terminee'."
    }

    $Tete = git rev-parse HEAD
    if ($Etat.Commit -eq $Tete) {
        Stop-Boucle "Aucun nouveau commit depuis la derniere revue ($($Etat.Verdict)). A toi de decider : $Rapport"
    }

    $Etat.Passes++
    $Etat.Rappels = 0
    $Passe = $Etat.Passes
    $Derniere = $Passe -ge $MaxPasses

    # 1. Compilation (seulement si du code C++ a change) : inutile de payer le QA si elle echoue
    $CodeModifie = git diff --name-only "$IntegrationBranch...HEAD" -- Source
    if ($CodeModifie) {
        $Erreurs = Test-Compilation $Racine
        if ($Erreurs) {
            if ($Derniere) {
                $Etat.Passes = 0
                Save-Etat $Etat $FichierEtat
                Stop-Boucle "La compilation echoue encore apres $Passe passes. A toi de regarder."
            }
            Save-Etat $Etat $FichierEtat
            Send-Agent "La compilation a echoue (passe $Passe/$MaxPasses). Corrige, commite, puis annonce 'Tache terminee'. Erreurs :`n$Erreurs"
        }
    }

    # 2. Revue QA
    $Verdict = Invoke-Qa $Branche $Rapport $Journal
    if (-not $Verdict) {
        Stop-Boucle "Le QA n'a pas rendu de verdict lisible. Detail : $Journal"
    }

    # Le rapport de revue est commite sur la branche pour suivre la fusion
    git add -- $Rapport | Out-Null
    git commit -m "[sf-09] Revue QA passe $Passe : $Verdict" -- $Rapport | Out-Null
    $Etat.Commit = git rev-parse HEAD
    $Etat.Verdict = $Verdict

    # 3. Aiguillage
    if ($Verdict -eq "FUSIONNABLE") {
        $Etat.Passes = 0
        Save-Etat $Etat $FichierEtat
        Stop-Boucle "Fusionnable. Lis les conditions dans $Rapport puis lance : .\scripts\Fusionner-Tache.ps1 -Branche $Branche"
    }
    if ($Derniere) {
        $Etat.Passes = 0
        Save-Etat $Etat $FichierEtat
        Stop-Boucle "Toujours a corriger apres $Passe passes. La boucle s'arrete, a toi de trancher : $Rapport"
    }
    Save-Etat $Etat $FichierEtat
    Send-Agent "Revue QA : A CORRIGER (passe $Passe/$MaxPasses). Lis $Rapport et corrige chaque ecart, recompile, mets a jour ton rapport, commite, puis annonce 'Tache terminee'. Si tu contestes un point, explique-le moi sans annoncer la fin."
}
catch {
    Stop-Boucle "Erreur dans Boucle-QA.ps1 : $($_.Exception.Message)"
}
