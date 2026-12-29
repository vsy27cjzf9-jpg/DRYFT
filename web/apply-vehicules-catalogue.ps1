$ErrorActionPreference = "Stop"

Set-Location (Join-Path $PSScriptRoot "..")

$htmlPath = ".\web\private\vehicules.html"
$jsPath = ".\web\public\vehicules.js"
$gestionPath = ".\web\public\vehicules-gestion.js"

$html = Get-Content $htmlPath -Raw -Encoding UTF8
$js = Get-Content $jsPath -Raw -Encoding UTF8
$gestion = Get-Content $gestionPath -Raw -Encoding UTF8

# Ajouter la nouvelle feuille de style et le script.
$html = $html.Replace(
    '<body class="workspace">',
    '<body class="workspace fleet-page">'
)

if (-not $html.Contains('/vehicules-catalogue.js')) {

    $html = $html.Replace(
        '</head>',
        '<link rel="stylesheet" href="/vehicules-catalogue.css"><script src="/vehicules-catalogue.js" defer></script></head>'
    )
}

# Corriger la fermeture du formulaire.
$html = $html -replace `
    '(?s)(<button type="submit" class="primary-button">\s*Enregistrer\s*</button>)\s*(</form>)', `
    ('$1' + "`r`n</div>`r`n" + '$2')

# Synchroniser le catalogue avec les filtres existants.
if (-not $js.Contains("dryft:vehicules")) {

    $pattern = '(?s)(liste\.appendChild\(tr\);\s*\}\);\s*)(\}\s*async function chargerVehicules\()'

    if ([regex]::Matches($js, $pattern).Count -ne 1) {
        throw "Fonction d'affichage introuvable."
    }

    $insertion = '$1' + `
        'window.dispatchEvent(new CustomEvent("dryft:vehicules", { detail: resultats }));' + `
        "`r`n" + '$2'

    $js = $js -replace $pattern, $insertion
}

# Corriger la redirection apres deconnexion.
$js = $js -replace `
    '(throw new Error\(\);\s*\})\s*(?=\}\s*catch\s*\(error\))', `
    ('$1' + "`r`n" + 'window.location.replace("/login.html");' + "`r`n")

# Retablir le titre de la colonne Actions.
$gestion = $gestion -replace `
    '(document\.getElementById\("actionsHeader"\))\s*(?=afficherVehicules\(\);)', `
    ('$1.hidden = false;' + "`r`n")

# Sauvegarder les originaux.
$backup = Join-Path $env:TEMP `
    ("DRYFT-vehicules-" + (Get-Date -Format "yyyyMMdd-HHmmss-fff"))

New-Item -ItemType Directory -Path $backup | Out-Null

Copy-Item $htmlPath, $jsPath, $gestionPath $backup

# Enregistrer.
Set-Content $htmlPath $html -Encoding UTF8
Set-Content $jsPath $js -Encoding UTF8
Set-Content $gestionPath $gestion -Encoding UTF8

Write-Host "CATALOGUE DRYFT INSTALLE" -ForegroundColor Green
Write-Host "Sauvegarde : $backup"