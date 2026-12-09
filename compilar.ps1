[CmdletBinding()]
param(
    [Alias('MsysRoot')][string]$RaizMsys = 'C:\msys64',
    [Alias('Test')][switch]$Testar,
    [Alias('Smoke')][switch]$TesteGrafico,
    [Alias('Run')][switch]$Executar
)

$ErrorActionPreference = 'Stop'
$pastaFerramentas = Join-Path $RaizMsys 'ucrt64\bin'
$compilador = Join-Path $pastaFerramentas 'g++.exe'
$cabecalhos = Join-Path $RaizMsys 'ucrt64\include'
$bibliotecas = Join-Path $RaizMsys 'ucrt64\lib'
foreach ($dependencia in @($compilador, (Join-Path $cabecalhos 'GL\freeglut.h'), (Join-Path $pastaFerramentas 'libfreeglut.dll'))) {
    if (-not (Test-Path -LiteralPath $dependencia)) { throw "Dependencia nao encontrada: $dependencia" }
}

$caminhoAnterior = $env:Path
Push-Location -LiteralPath $PSScriptRoot
try {
    $env:Path = $pastaFerramentas + [IO.Path]::PathSeparator + $caminhoAnterior
    New-Item -ItemType Directory -Path 'build' -Force | Out-Null
    $opcoesComuns = @('-std=c++17', '-O2', '-Wall', '-Wextra', '-Wpedantic', "-I$cabecalhos")
    $fontesNucleo = @('src/mecanica.cpp', 'src/goleiro.cpp', 'src/partida.cpp', 'src/apresentacao.cpp', 'src/encenacao.cpp')
    $argumentosJogo = $opcoesComuns + @('src/principal.cpp', 'src/desenho_interface.cpp', 'src/painel.cpp', 'src/tela_inicial.cpp', 'src/obj_model.cpp', 'src/game_models.cpp', 'src/audio.cpp', '-isystem', 'third_party') + $fontesNucleo + @("-L$bibliotecas", '-lfreeglut', '-lopengl32', '-lglu32', '-o', 'build/kick-function.exe')
    & $compilador @argumentosJogo
    if ($LASTEXITCODE -ne 0) { throw "Falha ao compilar o jogo (codigo $LASTEXITCODE)." }
    Write-Output 'Compilacao OK: build/kick-function.exe'
    if ($Testar) {
        foreach ($suite in @('mecanica', 'goleiro', 'partida', 'disposicao_fases', 'fases_avancadas', 'altura', 'previa_rastro', 'apresentacao')) {
            $argumentosTeste = $opcoesComuns + @("testes/testes_$suite.cpp") + $fontesNucleo + @('-o', "build/$suite-testes.exe")
            & $compilador @argumentosTeste
            if ($LASTEXITCODE -ne 0) { throw "Falha ao compilar testes: $suite." }
            & ".\build\$suite-testes.exe"
            if ($LASTEXITCODE -ne 0) { throw "Falha nos testes: $suite." }
        }
    }
    if ($TesteGrafico) {
        & '.\build\kick-function.exe' '--smoke-test'
        if ($LASTEXITCODE -ne 0) { throw 'Falha na verificacao grafica.' }
    }
    if ($Executar) { & '.\build\kick-function.exe' }
} finally {
    $env:Path = $caminhoAnterior
    Pop-Location
}
