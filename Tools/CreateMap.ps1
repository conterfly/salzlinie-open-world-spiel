<#
.SYNOPSIS
    Legt die Karte L_M1 mit Gelände, Straßenblock, Beleuchtung und Startplatz an. Eine vorhandene bleibt unverändert.
    Exitcode 0 bei Erfolg, 1 bei Fehler. Vorher Tools\CreateAssets.ps1 ausführen und den Editor schließen.
    Braucht eine Grafikkarte, weil Unreal das Gelände auf ihr berechnet.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\CreateMap.ps1
#>
[CmdletBinding()]
param(
    # Engine-Hauptordner, Standard ist SL_ENGINE, sonst sucht das Skript UE 5.9 selbst
    [string]$Engine = $env:SL_ENGINE,
    # .uproject-Datei, Standard ist Salzlinie.uproject
    [string]$Project = '',
    # Der erste Start mit Grafik kann wegen der Shader lange dauern
    [int]$TimeoutMinutes = 45
)

$ErrorActionPreference = 'Stop'

try {
    . (Join-Path $PSScriptRoot 'SLCommon.ps1')
    Initialize-SLConsole

    $ProjectFile = Resolve-SLProject -Path $Project
    $EngineRoot = Resolve-SLEngine -Path $Engine
    $MapFile = Join-Path $ProjectFile.DirectoryName 'Content/SL/World/L_M1.umap'
    if (Test-Path -LiteralPath $MapFile) {
        Write-Host 'KARTE SCHON DA, sie bleibt unverändert' -ForegroundColor Green
        exit 0
    }

    $LogFile = New-SLLogPath -Path '' -ProjectDir $ProjectFile.DirectoryName -Name 'CreateMap'
    $Run = Invoke-SLEditor -EngineRoot $EngineRoot -ProjectFile $ProjectFile -Commands 'sl.Map.Create Quit' `
        -LogFile $LogFile -TimeoutMinutes $TimeoutMinutes

    $Lines = @()
    if (Test-Path -LiteralPath $LogFile) {
        $Lines = @(Get-Content -LiteralPath $LogFile -Encoding UTF8 | Where-Object { $_ -match 'LogSLEditor: ' } |
            ForEach-Object { $_ -replace '^.*LogSLEditor: ', '' })
    }
    Write-Host ''
    foreach ($Line in $Lines) {
        Write-Host $Line -ForegroundColor $(if ($Line.StartsWith('Error')) { 'Red' } elseif ($Line.StartsWith('Warning')) { 'Yellow' } else { 'Gray' })
    }
    Write-Host ('Dauer: {0:N1} s | Editor-Exitcode: {1}' -f $Run.Seconds, $Run.ExitCode)
    Write-Host "Protokoll: $LogFile"

    # Ohne die Schlusszeile kannte der Editor den Befehl nicht oder ist vorher abgestürzt.
    $Reported = @($Lines | Where-Object { $_ -match 'Karte angelegt: ' }).Count -gt 0
    if (-not $Reported -or -not (Test-Path -LiteralPath $MapFile)) {
        Write-Host 'KARTE NICHT ANGELEGT' -ForegroundColor Red
        exit 1
    }
    if ($Run.ExitCode -ne 0) { Write-Warning "Die Karte ist gespeichert, der Editor endete aber mit Exitcode $($Run.ExitCode)." }
    Write-Host 'KARTE ANGELEGT' -ForegroundColor Green
    exit 0
}
catch {
    Write-Host "FEHLER: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
