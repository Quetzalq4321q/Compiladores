# Reune los binarios, pruebas y documentos en un ZIP portatil para Windows x64.
param(
    [string]$BuildDir = "cmake-build-release-portable",
    [string]$PackageName = "Compiladores-portable-windows-x64"
)

$ErrorActionPreference = "Stop"
if ($PackageName -notmatch '^[A-Za-z0-9_-]+(\.[A-Za-z0-9_-]+)*$') {
    throw "PackageName admite letras, numeros, guiones, guiones bajos y puntos entre componentes."
}
$root = $PSScriptRoot
$build = Join-Path $root $BuildDir
$stage = Join-Path $root "dist\$PackageName"
$zip = Join-Path $root "dist\$PackageName.zip"

foreach ($name in @("Compiladores.exe", "compilador_lp.exe")) {
    if (-not (Test-Path (Join-Path $build $name))) {
        throw "Falta $name en $build. Compila primero en modo Release."
    }
}

$cache = Get-Content (Join-Path $build "CMakeCache.txt")
$compilerEntry = $cache | Where-Object { $_ -match '^CMAKE_CXX_COMPILER:[^=]+=' } | Select-Object -First 1
if (-not $compilerEntry) { throw "No se encontro el compilador en CMakeCache.txt" }
$compiler = ($compilerEntry -split '=', 2)[1]
$mingwBin = Split-Path $compiler -Parent

New-Item -ItemType Directory -Path (Join-Path $root "dist") -Force | Out-Null
if (Test-Path $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }
if (Test-Path $zip) { Remove-Item -LiteralPath $zip -Force }
New-Item -ItemType Directory -Path $stage | Out-Null
New-Item -ItemType Directory -Path (Join-Path $stage "output") | Out-Null
"Los reportes se generan aqui." | Set-Content (Join-Path $stage "output\LEEME.txt") -Encoding UTF8

Copy-Item (Join-Path $build "Compiladores.exe") $stage
Copy-Item (Join-Path $build "compilador_lp.exe") $stage
Copy-Item (Join-Path $root "input") $stage -Recurse
Copy-Item (Join-Path $root "tests") $stage -Recurse
foreach ($doc in @("README.md", "MANUAL_USUARIO.md", "INFORME_ENTREGABLE2.md", "CHANGELOG.md")) {
    Copy-Item (Join-Path $root $doc) $stage
}
$docsStage = New-Item -ItemType Directory -Path (Join-Path $stage "docs")
foreach ($doc in @("INFORME_FINAL.md", "Informe_Final_Compiladores_LP.pdf")) {
    Copy-Item (Join-Path $root "docs\$doc") $docsStage.FullName
}
Copy-Item (Join-Path $root "docs\informe-ieee") $docsStage.FullName -Recurse
$sourcesStage = New-Item -ItemType Directory -Path (Join-Path $stage "src")
Copy-Item (Join-Path $root "src\semantica") $sourcesStage.FullName -Recurse
foreach ($source in @("SemanticAnalyzer.h", "SemanticAnalyzer.cpp")) {
    Copy-Item (Join-Path $root "src\$source") $sourcesStage.FullName
}
foreach ($dll in @("libgcc_s_seh-1.dll", "libstdc++-6.dll", "libwinpthread-1.dll")) {
    $source = Join-Path $mingwBin $dll
    if (Test-Path $source) { Copy-Item $source $stage }
}

@'
@echo off
cd /d "%~dp0"
start "" "%~dp0Compiladores.exe"
'@ | Set-Content (Join-Path $stage "abrir_gui.bat") -Encoding Ascii
@'
@echo off
cd /d "%~dp0"
"%~dp0compilador_lp.exe" %*
pause
'@ | Set-Content (Join-Path $stage "ejecutar_cli.bat") -Encoding Ascii
@'
COMPILADORES LP - VERSION PORTABLE PARA WINDOWS x64

1. Extrae todo el ZIP a una carpeta con permisos de escritura.
2. Abre abrir_gui.bat para usar la interfaz grafica.
3. Abre ejecutar_cli.bat para procesar input/ejemplo.lp.
4. Para procesar otro archivo desde una terminal:
   ejecutar_cli.bat "ruta\a\programa.lp"
5. Para demostrar una regla sin ejecutar el programa:
   ejecutar_cli.bat --no-run tests\semantica\S03_asignacion.lp

Los reportes se guardan en output/, incluido tabla_semantica.txt y ast.svg.
tests/semantica/README.md enlaza los ejemplos y el codigo de las diez reglas.
El informe IEEE y sus fuentes editables se encuentran en docs/.
'@ | Set-Content (Join-Path $stage "LEEME_PORTABLE.txt") -Encoding UTF8

Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zip -CompressionLevel Optimal
Write-Output $zip
