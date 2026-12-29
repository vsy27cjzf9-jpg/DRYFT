Set-Location (Join-Path $PSScriptRoot "..")

$pg = "C:\Program Files\PostgreSQL\19"
$env:Path = "$pg\bin;$env:Path"

$secret = Read-Host "Mot de passe dryft_app" -AsSecureString
$ptr = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($secret)

try {
    $env:DRYFT_DB_PASSWORD = [Runtime.InteropServices.Marshal]::PtrToStringBSTR($ptr)

    & "$PSScriptRoot\server.exe"
}
finally {
    [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($ptr)
    Remove-Item Env:DRYFT_DB_PASSWORD -ErrorAction SilentlyContinue
}