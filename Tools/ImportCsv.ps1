<#
.SYNOPSIS
    Importiert Definitionen aus einer CSV-Datei, je Zeile ein Data Asset. Vorhandene Assets werden aktualisiert.
    Fehlerhafte Zeilen werden mit Zeilennummer gemeldet und übersprungen.
    Exitcode 0 ohne Fehler, sonst 1. Vorher Tools\Build.ps1 ausführen und den Editor schließen.
.DESCRIPTION
    Kopfzeile = Feldnamen der Klasse, die Spalte Id ist Pflicht. Beispiele liegen in SourceData\006_Datenmodell.
    Excel: „Speichern unter“ mit Dateityp „CSV UTF-8“.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\ImportCsv.ps1 -Csv SourceData\006_Datenmodell\SLVehicleDef.csv -Folder /Game/SL/Core/006_Datenmodell
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$Csv,
    # Zielordner im Projekt, muss unter /Game/SL/ liegen
    [Parameter(Mandatory = $true)]
    [string]$Folder,
    # Klasse ohne U davor, Standard ist der Dateiname
    [string]$Class = '',
    # Engine-Hauptordner, Standard ist die Umgebungsvariable SL_ENGINE
    [string]$Engine = $env:SL_ENGINE,
    # .uproject-Datei, Standard ist Salzlinie.uproject
    [string]$Project = ''
)

$ErrorActionPreference = 'Stop'

try {
    . (Join-Path $PSScriptRoot 'SLCommon.ps1')
    Initialize-SLConsole

    if (-not (Test-Path -LiteralPath $Csv -PathType Leaf)) { throw "CSV-Datei fehlt: $Csv" }
    $CsvFile = Get-Item -LiteralPath $Csv
    if (-not $Class) { $Class = $CsvFile.BaseName }

    $Result = Invoke-SLCommandlet -Engine $Engine -Project $Project -Name 'SLImportCsv' `
        -Arguments @("-Csv=$($CsvFile.FullName)", "-Class=$Class", "-Folder=$Folder") `
        -SummaryPattern 'CSV-Import: \d+ neu, \d+ aktualisiert, \d+ Fehler'
    if (-not $Result.Success) {
        if ($Result.Summary) { Write-Host $Result.Summary -ForegroundColor Yellow }
        Write-Host "CSV-IMPORT MIT FEHLERN (Editor-Exitcode $($Result.ExitCode))" -ForegroundColor Red
        $Result.Errors | Select-Object -First 50 | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }
        exit 1
    }
    Write-Host $Result.Summary -ForegroundColor Green
    Write-Host 'CSV IMPORTIERT' -ForegroundColor Green
    exit 0
}
catch {
    Write-Host "FEHLER: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
