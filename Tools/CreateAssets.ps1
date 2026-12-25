<#
.SYNOPSIS
    Legt fehlende Data Assets an (Module 002, 003, 006, 009 und 013). Vorhandene bleiben unverändert.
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

    $Result = Invoke-SLCommandlet -Engine $Engine -Project $Project -Name 'SLCreateAssets' `
        -SummaryPattern 'Assets neu: \d+, schon vorhanden: \d+'
    if (-not $Result.Success) {
        Write-Host "ASSETS NICHT ANGELEGT (Editor-Exitcode $($Result.ExitCode))" -ForegroundColor Red
        $Result.Errors | Select-Object -First 10 | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }
        exit 1
    }
    Write-Host $Result.Summary -ForegroundColor Green
    Write-Host 'ASSETS ANGELEGT' -ForegroundColor Green
    exit 0
}
catch {
    Write-Host "FEHLER: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
