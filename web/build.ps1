$ErrorActionPreference = "Stop"

Set-Location (Join-Path $PSScriptRoot "..")

$gpp = "C:\Users\g\Downloads\winlibs-x86_64-posix-seh-gcc-16.2.0-mingw-w64ucrt-14.0.0-r3\mingw64\bin\g++.exe"

$pg = "C:\Program Files\PostgreSQL\19"

$env:Path = "$pg\bin;$env:Path"

if (!(Test-Path $gpp)) {
    throw "Compilateur G++ introuvable."
}

$sources = @(
    "web/server.cpp"
    "src/data/ConnexionBD.cpp"
    "src/data/repositories/UtilisateurRepository.cpp"
    "src/data/repositories/VehiculeRepository.cpp"
    "src/data/repositories/ClientRepository.cpp"
    "src/business/models/Vehicule.cpp"
    "src/data/repositories/ReservationRepository.cpp"
    "src/data/repositories/LocationRepository.cpp"
)

& $gpp -std=c++17 -O2 -finput-charset=UTF-8 -fexec-charset=UTF-8 -D_WIN32_WINNT=0x0A00 -I "$pg\include" @sources -L "$pg\bin" -lpq -lws2_32 -lcrypt32 -liphlpapi -lbcrypt -o web/server.exe

if ($LASTEXITCODE -ne 0) {
    throw "Echec de la compilation."
}

Write-Host "[OK] DRYFT compile avec succes." -ForegroundColor Green