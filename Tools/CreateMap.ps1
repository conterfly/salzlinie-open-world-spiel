<#
.SYNOPSIS
    Legt die Spielkarte L_Veyara an, dazu L_M1 und die Testkarten L_Test_Template und L_Test_010.
    Vorhandene Karten bleiben unverändert.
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

function New-SLMap {
    # Startet den Editor mit dem Befehl, der eine Karte anlegt. $true, wenn die Karte danach da ist.
    param([string]$EngineRoot, [System.IO.FileInfo]$ProjectFile, [string]$MapPath, [string]$Command, [int]$TimeoutMinutes)

    $Name = Split-Path -Leaf $MapPath
    $MapFile = Join-Path $ProjectFile.DirectoryName "Content/$MapPath.umap"
    if (Test-Path -LiteralPath $MapFile) {
        Write-Host "$Name SCHON DA, die Karte bleibt unverändert" -ForegroundColor Green
        return $true
    }

    $LogFile = New-SLLogPath -Path '' -ProjectDir $ProjectFile.DirectoryName -Name "CreateMap_$Name"
    $Run = Invoke-SLEditor -EngineRoot $EngineRoot -ProjectFile $ProjectFile -Commands "$Command Quit" `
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
        Write-Host "$Name NICHT ANGELEGT" -ForegroundColor Red
        return $false
    }
    if ($Run.ExitCode -ne 0) { Write-Warning "Die Karte ist gespeichert, der Editor endete aber mit Exitcode $($Run.ExitCode)." }
    Write-Host "$Name ANGELEGT" -ForegroundColor Green
    return $true
}

try {
    . (Join-Path $PSScriptRoot 'SLCommon.ps1')
    Initialize-SLConsole

    $ProjectFile = Resolve-SLProject -Path $Project
    $EngineRoot = Resolve-SLEngine -Path $Engine
    $Maps = [ordered]@{
        'SL/World/L_Veyara'                                         = 'sl.Map.CreateWorld'
        'SL/World/L_M1'                                             = 'sl.Map.Create'
        'SL/Core/008_Automatische-Tests/Testkarten/L_Test_Template' = 'sl.Map.CreateTest'
        'SL/Core/008_Automatische-Tests/Testkarten/L_Test_010'      = 'sl.Map.CreateTrack'
    }
    $AllDone = $true
    foreach ($MapPath in $Maps.Keys) {
        $Done = New-SLMap -EngineRoot $EngineRoot -ProjectFile $ProjectFile -MapPath $MapPath -Command $Maps[$MapPath] -TimeoutMinutes $TimeoutMinutes
        $AllDone = $AllDone -and $Done
    }
    exit $(if ($AllDone) { 0 } else { 1 })
}
catch {
    Write-Host "FEHLER: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
