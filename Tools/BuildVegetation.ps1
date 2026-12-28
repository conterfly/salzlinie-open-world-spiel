<#
.SYNOPSIS
    Setzt Bäume, Büsche und Straßenbäume in die Spielkarte. Gras gehört nicht dazu, das entsteht erst im Spiel rund um die Kamera.
    Exitcode 0 bei Erfolg, 1 bei Fehler. Vorher Tools\CreateMap.ps1 ausführen und den Editor schließen.
    Braucht eine Grafikkarte. Nach Änderungen an Straßen, Gelände oder DA_VegetationSettings erneut starten, danach Tools\BuildHlods.ps1.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\BuildVegetation.ps1
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\BuildVegetation.ps1 -IfNeeded
#>
[CmdletBinding()]
param(
    # Engine-Hauptordner, Standard ist SL_ENGINE, sonst sucht das Skript UE 5.9 selbst
    [string]$Engine = $env:SL_ENGINE,
    # .uproject-Datei, Standard ist Salzlinie.uproject
    [string]$Project = '',
    # Karte mit PCG-Volumen, im Editor stellt sie der Befehl sl.Vegetation.Place auf
    [ValidatePattern('^/Game/[A-Za-z0-9_/-]+$')]
    [string]$Map = '/Game/SL/World/L_Veyara',
    # Nur, wenn die Karte seit dem letzten Lauf gespeichert wurde
    [switch]$IfNeeded
)

$ErrorActionPreference = 'Stop'

try {
    . (Join-Path $PSScriptRoot 'SLCommon.ps1')
    Initialize-SLConsole

    $ProjectFile = Resolve-SLProject -Path $Project
    $Name = Split-Path -Leaf $Map
    $MapFile = (Join-Path $ProjectFile.DirectoryName ($Map -replace '^/Game/', 'Content/')) + '.umap'
    if (-not (Test-Path -LiteralPath $MapFile)) {
        throw "$Name fehlt: $MapFile. Die Karte legt Tools\CreateMap.ps1 an."
    }

    # Merkt sich, für welchen Stand der Karte die Pflanzen gelten.
    $StampFile = Join-Path $ProjectFile.DirectoryName "Saved/Vegetation/$Name.txt"
    if ($IfNeeded -and (Test-Path -LiteralPath $StampFile)) {
        $Stamp = (Get-Content -LiteralPath $StampFile -Encoding UTF8 | Select-Object -First 1)
        if ($Stamp -eq (Get-Item -LiteralPath $MapFile).LastWriteTimeUtc.ToString('o')) {
            Write-Host "$Name PFLANZEN SCHON DA" -ForegroundColor Green
            exit 0
        }
    }

    $Arguments = @($Map, '-Builder=PCGWorldPartitionBuilder', '-IncludeGraphNames=PCG_Forest;PCG_StreetTrees', '-GenerateComponentEditingModeNormal')
    $Result = Invoke-SLCommandlet -Engine $Engine -Project $Project -Name 'WorldPartitionBuilderCommandlet' `
        -Arguments $Arguments -SummaryPattern 'Generation complete, \d+ packages dirtied|At least one component was generated' -Graphics
    if (-not $Result.Success) {
        Write-Host "$Name PFLANZEN NICHT GESETZT (Editor-Exitcode $($Result.ExitCode))" -ForegroundColor Red
        $Result.Errors | Select-Object -First 10 | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }
        Write-Host '  Ohne PCG-Volumen in der Karte: L_Veyara öffnen, sl.Vegetation.Place in die Konsole, File > Save All, Editor schließen.' -ForegroundColor Yellow
        exit 1
    }
    New-Item -ItemType Directory -Path (Split-Path -Parent $StampFile) -Force | Out-Null
    (Get-Item -LiteralPath $MapFile).LastWriteTimeUtc.ToString('o') | Set-Content -LiteralPath $StampFile -Encoding UTF8
    Write-Host "$Name PFLANZEN GESETZT ($($Result.Summary))" -ForegroundColor Green
    exit 0
}
catch {
    Write-Host "FEHLER: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
