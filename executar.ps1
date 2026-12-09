[CmdletBinding()]
param([Alias('MsysRoot')][string]$RaizMsys = 'C:\msys64')
$ErrorActionPreference = 'Stop'
$executavel = Join-Path $PSScriptRoot 'build\kick-function.exe'
if (-not (Test-Path -LiteralPath $executavel)) { throw 'Compile primeiro com .\compilar.ps1' }
$caminhoAnterior = $env:Path
Push-Location -LiteralPath $PSScriptRoot
try {
    $env:Path = (Join-Path $RaizMsys 'ucrt64\bin') + [IO.Path]::PathSeparator + $caminhoAnterior
    & $executavel
    if ($LASTEXITCODE -ne 0) { throw "O jogo encerrou com codigo $LASTEXITCODE." }
} finally {
    $env:Path = $caminhoAnterior
    Pop-Location
}
