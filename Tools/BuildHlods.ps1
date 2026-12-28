<#
.SYNOPSIS
    Baut die Fernmodelle (HLOD) der Karten mit World Partition. Ohne sie endet die Stadt an der Ladeentfernung.
    Exitcode 0 bei Erfolg, 1 bei Fehler. Vorher Tools\CreateMap.ps1 ausführen und den Editor schließen.
    Braucht eine Grafikkarte. Der erste Lauf baut alles, danach nur, was sich geändert hat.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\BuildHlods.ps1
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\BuildHlods.ps1 -Map /Game/SL/World/L_Veyara -Rebuild
#>
[CmdletBinding()]
param(
    # Engine-Hauptordner, Standard ist SL_ENGINE, sonst sucht das Skript UE 5.9 selbst
    [string]$Engine = $env:SL_ENGINE,
    # .uproject-Datei, Standard ist Salzlinie.uproject
    [string]$Project = '',
    # Nur diese Karte, Standard sind die Spielkarte und die Teststrecke
    [ValidatePattern('^(/Game/[A-Za-z0-9_/-]+)?$')]
    [string]$Map = '',
    # Baut auch, was unverändert ist, z. B. nach neuen Einstellungen der HLOD Layer
    [switch]$Rebuild
)

$ErrorActionPreference = 'Stop'

try {
    . (Join-Path $PSScriptRoot 'SLCommon.ps1')
    Initialize-SLConsole

    $ProjectFile = Resolve-SLProject -Path $Project
    $Maps = @(if ($Map) { $Map } else { '/Game/SL/World/L_Veyara'; '/Game/SL/Core/008_Automatische-Tests/Testkarten/L_Test_010' })
    $AllDone = $true
    foreach ($MapPath in $Maps) {
        $Name = Split-Path -Leaf $MapPath
        $MapFile = Join-Path $ProjectFile.DirectoryName ($MapPath -replace '^/Game/', 'Content/')
        if (-not (Test-Path -LiteralPath "$MapFile.umap")) {
            Write-Host "$Name fehlt: $MapFile.umap. Die Karten legt Tools\CreateMap.ps1 an." -ForegroundColor Red
            $AllDone = $false
            continue
        }

        $Arguments = @($MapPath, '-Builder=WorldPartitionHLODsBuilder')
        if ($Rebuild) { $Arguments += @('-SetupHLODs', '-RebuildHLODs') }
        $Result = Invoke-SLCommandlet -Engine $Engine -Project $Project -Name 'WorldPartitionBuilderCommandlet' `
            -Arguments $Arguments -SummaryPattern 'Built \d+ HLOD actors' -Graphics
        if ($Result.Success) {
            Write-Host "$Name FERNMODELLE FERTIG ($($Result.Summary))" -ForegroundColor Green
        }
        else {
            $AllDone = $false
            Write-Host "$Name FERNMODELLE NICHT GEBAUT (Editor-Exitcode $($Result.ExitCode))" -ForegroundColor Red
            $Result.Errors | Select-Object -First 10 | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }
        }
    }
    exit $(if ($AllDone) { 0 } else { 1 })
}
catch {
    Write-Host "FEHLER: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
