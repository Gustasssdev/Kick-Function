[CmdletBinding()]
param([string]$MsysRoot = 'C:\msys64')
$ErrorActionPreference = 'Stop'
$executable = Join-Path $PSScriptRoot 'build\kick-function.exe'
if (-not (Test-Path -LiteralPath $executable)) { throw 'Compile primeiro com .\build.ps1' }
$savedPath = $env:Path
Push-Location -LiteralPath $PSScriptRoot
try {
    $env:Path = (Join-Path $MsysRoot 'ucrt64\bin') + [IO.Path]::PathSeparator + $savedPath
    & $executable
    if ($LASTEXITCODE -ne 0) { throw "O jogo encerrou com codigo $LASTEXITCODE." }
} finally {
    $env:Path = $savedPath
    Pop-Location
}
