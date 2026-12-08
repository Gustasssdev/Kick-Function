[CmdletBinding()]
param(
    [string]$MsysRoot = 'C:\msys64',
    [switch]$Test,
    [switch]$Smoke,
    [switch]$Run
)

$ErrorActionPreference = 'Stop'
$toolBin = Join-Path $MsysRoot 'ucrt64\bin'
$compiler = Join-Path $toolBin 'g++.exe'
$includes = Join-Path $MsysRoot 'ucrt64\include'
$libraries = Join-Path $MsysRoot 'ucrt64\lib'
foreach ($required in @($compiler, (Join-Path $includes 'GL\freeglut.h'), (Join-Path $toolBin 'libfreeglut.dll'))) {
    if (-not (Test-Path -LiteralPath $required)) { throw "Dependencia nao encontrada: $required" }
}

$savedPath = $env:Path
Push-Location -LiteralPath $PSScriptRoot
try {
    $env:Path = $toolBin + [IO.Path]::PathSeparator + $savedPath
    New-Item -ItemType Directory -Path 'build' -Force | Out-Null
    $common = @('-std=c++17', '-O2', '-Wall', '-Wextra', '-Wpedantic', "-I$includes")
    $coreSources = @('src/mechanics.cpp', 'src/goalkeeper.cpp', 'src/match.cpp', 'src/presentation.cpp')
    $gameArgs = $common + @('src/main.cpp', 'src/ui_draw.cpp', 'src/hud.cpp') + $coreSources + @("-L$libraries", '-lfreeglut', '-lopengl32', '-lglu32', '-o', 'build/kick-function.exe')
    & $compiler @gameArgs
    if ($LASTEXITCODE -ne 0) { throw "Falha ao compilar o jogo (codigo $LASTEXITCODE)." }
    Write-Output 'Build OK: build/kick-function.exe'
    if ($Test) {
        foreach ($suite in @('mechanics', 'goalkeeper', 'match', 'phase_layout', 'advanced', 'height', 'feedback', 'presentation')) {
            $testArgs = $common + @("tests/$($suite)_tests.cpp") + $coreSources + @('-o', "build/$suite-tests.exe")
            & $compiler @testArgs
            if ($LASTEXITCODE -ne 0) { throw "Falha ao compilar testes: $suite." }
            & ".\build\$suite-tests.exe"
            if ($LASTEXITCODE -ne 0) { throw "Falha nos testes: $suite." }
        }
    }
    if ($Smoke) {
        & '.\build\kick-function.exe' '--smoke-test'
        if ($LASTEXITCODE -ne 0) { throw 'Falha na verificacao grafica.' }
    }
    if ($Run) { & '.\build\kick-function.exe' }
} finally {
    $env:Path = $savedPath
    Pop-Location
}
