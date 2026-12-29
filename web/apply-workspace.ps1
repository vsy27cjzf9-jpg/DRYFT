$ErrorActionPreference = "Stop"

Set-Location (Join-Path $PSScriptRoot "..")

$dashboard = Get-Content `
    ".\web\private\dashboard.html" -Raw -Encoding UTF8

$pattern = '(?is)<aside\b[^>]*>.*?</aside>'

$template = [regex]::Matches($dashboard, $pattern)

if ($template.Count -ne 1) {
    throw "Menu du dashboard introuvable."
}

$sidebar = $template[0].Value

# Adapter le menu aux autres pages.
$sidebar = $sidebar.Replace(
    'href="#flotte"',
    'href="/dashboard#flotte"'
)

$sidebar = $sidebar -replace `
    'class="active"\s+aria-current="page"', ''

$pages = @(
    "vehicules",
    "clients",
    "reservations",
    "locations"
)

$backup = Join-Path $env:TEMP `
    ("DRYFT-backup-" + (Get-Date -Format "yyyyMMdd-HHmmss-fff"))

New-Item -ItemType Directory -Path $backup | Out-Null

# Preparer les modifications avant de les enregistrer.
$updates = @{}

foreach ($page in $pages) {

    $path = ".\web\private\$page.html"

    $html = Get-Content $path -Raw -Encoding UTF8

    $oldSidebar = [regex]::Matches($html, $pattern)

    if ($oldSidebar.Count -ne 1) {
        throw "Menu introuvable : $page"
    }

    $href = 'href="/' + $page + '"'

    $pageSidebar = $sidebar.Replace(
        $href,
        ($href + ' class="active" aria-current="page"')
    )

    $html = $html.Replace(
        $oldSidebar[0].Value,
        $pageSidebar
    )

    $html = $html.Replace(
        '<body>',
        '<body class="workspace">'
    )

    if (-not $html.Contains('href="/workspace.css"')) {

        $html = $html.Replace(
            '</head>',
            '<link rel="stylesheet" href="/workspace.css"></head>'
        )
    }

    if (-not $html.Contains('src="/workspace.js"')) {

        $html = $html.Replace(
            '</head>',
            '<script src="/workspace.js" defer></script></head>'
        )
    }

    $updates[$path] = $html
}

# Enregistrer les pages.
foreach ($path in $updates.Keys) {

    Copy-Item $path $backup

    Set-Content $path $updates[$path] -Encoding UTF8

    Write-Host "[OK] $path" -ForegroundColor Green
}

# Isoler les variables JavaScript du menu.
$jsPath = ".\web\public\workspace.js"

$js = Get-Content $jsPath -Raw -Encoding UTF8

if (-not $js.TrimStart().StartsWith('(() => {')) {

    Copy-Item $jsPath $backup

    $js = "(() => {`r`n" + $js + "`r`n})();"

    Set-Content $jsPath $js -Encoding UTF8
}

Write-Host ""
Write-Host "DESIGN DRYFT APPLIQUE AUX 4 PAGES" -ForegroundColor Green

Write-Host "Sauvegarde originale : $backup"