<#
.SYNOPSIS
    Legt fehlende Data Assets an (Module 002 und 003). Vorhandene bleiben unverändert.
    Exitcode 0 bei Erfolg, 1 bei Fehler. Vorher Tools\Build.ps1 ausführen und den Editor schließen.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\CreateAssets.ps1
#>
[CmdletBinding()]
param(
    # Engine-Hauptordner, Standard ist die Umgebungsvariable SL_ENGINE
    [string]$Engine = $env:SL_ENGINE,
    # .uproject-Datei, Standard ist Salzlinie.uproject
    [string]$Project = ''
)

$ErrorActionPreference = 'Stop'

try {
    . (Join-Path $PSScriptRoot 'SLCommon.ps1')
    Initialize-SLConsole

    $ProjectFile = Resolve-SLProject -Path $Project
    $EngineRoot = Resolve-SLEngine -Path $Engine
    $EditorExe = Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
    if (-not (Test-Path -LiteralPath $EditorExe)) { throw "UnrealEditor-Cmd.exe fehlt: $EditorExe" }

    $LogFile = New-SLLogPath -Path '' -ProjectDir $ProjectFile.DirectoryName -Name 'CreateAssets'
    $Result = Invoke-SLTool -FilePath $EditorExe -LogFile $LogFile -Arguments @(
        $ProjectFile.FullName, '-run=SLCreateAssets', '-unattended', '-nopause', '-nosplash', '-nullrhi', '-stdout', '-FullStdOutLogOutput')

    # Nur diese Zeile beweist, dass der Erzeuger wirklich lief.
    $Summary = Get-Content -LiteralPath $LogFile -Encoding UTF8 |
        Where-Object { $_ -match 'Assets neu: (\d+), schon vorhanden: (\d+)' } | Select-Object -Last 1

    Write-Host ''
    Write-Host "Protokoll: $LogFile"
    if ($Result.ExitCode -ne 0 -or -not $Summary) {
        Write-Host "ASSETS NICHT ANGELEGT (Editor-Exitcode $($Result.ExitCode))" -ForegroundColor Red
        $Result.Errors | Select-Object -First 10 | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }
        exit 1
    }
    Write-Host ($Summary -replace '.*(Assets neu: )', '$1') -ForegroundColor Green
    Write-Host 'ASSETS ANGELEGT' -ForegroundColor Green
    exit 0
}
catch {
    Write-Host "FEHLER: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
