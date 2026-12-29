<#
.SYNOPSIS
    Baut das Projekt, legt fehlende Assets und Karten an, startet die Tests und packt alle Protokolle in ein ZIP.
    Bricht beim ersten Fehler ab, das ZIP entsteht trotzdem. Exitcode 0, wenn alles grün ist, sonst 1.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\Check.ps1
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\Check.ps1 -Measure
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\Check.ps1 -Measure -Repeat 50
#>
[CmdletBinding()]
param(
    # Engine-Hauptordner, Standard ist SL_ENGINE, sonst sucht das Skript UE 5.9 selbst
    [string]$Engine = $env:SL_ENGINE,
    # .uproject-Datei, Standard ist Salzlinie.uproject
    [string]$Project = '',
    # Zusätzlich die Tests mit Grafikkarte und die Messflüge, rund 90 min länger, davon 30 min Dauerfahrt. Danach müssen alle Tests aus STATUS.md gelaufen sein.
    [switch]$Measure,
    # Startet danach jeden Logiktest so oft und meldet wackelnde Tests. 50 dauert bis zu 2,5 Stunden.
    [ValidateRange(0, 1000)]
    [int]$Repeat = 0
)

$ErrorActionPreference = 'Stop'

function Copy-SLResult {
    # Kopiert alle Dateien eines Ordners, die seit dem Start neu sind, und liefert ihre Anzahl.
    param([string]$SavedDir, [string]$Folder, [string]$TargetDir, [datetime]$Since)

    $Source = Join-Path $SavedDir $Folder
    if (-not (Test-Path -LiteralPath $Source)) { return 0 }
    $Files = @(Get-ChildItem -LiteralPath $Source -Recurse -File | Where-Object { $_.LastWriteTime -ge $Since })
    foreach ($File in $Files) {
        $Target = Join-Path $TargetDir $File.FullName.Substring($SavedDir.Length).TrimStart('\', '/')
        New-Item -ItemType Directory -Path (Split-Path -Parent $Target) -Force | Out-Null
        Copy-Item -LiteralPath $File.FullName -Destination $Target
    }
    return $Files.Count
}

try {
    . (Join-Path $PSScriptRoot 'SLCommon.ps1')
    Initialize-SLConsole

    $ProjectFile = Resolve-SLProject -Path $Project
    $EngineRoot = Resolve-SLEngine -Path $Engine
    if (Get-Process -Name 'UnrealEditor' -ErrorAction SilentlyContinue) {
        throw 'Der Unreal-Editor läuft noch. Bitte speichern, schließen und neu starten.'
    }

    $Steps = @(
        @{ Name = 'Bauen'; Script = 'Build.ps1'; Arguments = @(); Required = $true }
        @{ Name = 'Assets anlegen'; Script = 'CreateAssets.ps1'; Arguments = @(); Required = $true }
        @{ Name = 'Karten anlegen'; Script = 'CreateMap.ps1'; Arguments = @(); Required = $false }
        @{ Name = 'Pflanzen setzen'; Script = 'BuildVegetation.ps1'; Arguments = @('-IfNeeded'); Required = $false }
        @{ Name = 'Tests'; Script = 'Test.ps1'; Arguments = @(); Required = $false }
    )
    if ($Measure) {
        $Steps += @{ Name = 'Fernmodelle bauen'; Script = 'BuildHlods.ps1'; Arguments = @(); Required = $false }
        foreach ($Filter in @('SL.World.013', 'SL.Render.025')) {
            $Steps += @{ Name = "Grafik $Filter"; Script = 'Test.ps1'; Arguments = @('-Filter', $Filter, '-Graphics'); Required = $false }
        }
        foreach ($Filter in @('SL.World.015.GpuCost', 'SL.Render.021.GpuCost', 'SL.Render.022.GpuCost', 'SL.Render.023.GpuCost', 'SL.Render.025.TexturePool', 'SL.Render.026.GpuCost', 'SL.Render.027.GpuCost', 'SL.Render.028.GpuCost', 'SL.Render.029.ExposureTime', 'SL.Render.029.GpuCost', 'SL.Render.030.TargetFps', 'SL.Render.030.DynResReact', 'SL.Vehicle.042.LodCost')) {
            $Steps += @{ Name = "Messung $Filter"; Script = 'Test.ps1'; Arguments = @('-Filter', $Filter, '-Game'); Required = $false }
        }
        foreach ($Filter in @('SL.World.010.Drive250', 'SL.World.010.Preload', 'SL.World.010.UnloadAll', 'SL.World.010.HlodSwap')) {
            $Steps += @{ Name = "Fahrt $Filter"; Script = 'Test.ps1'; Arguments = @('-Filter', $Filter, '-Game'); Required = $false }
        }
        $Steps += @{ Name = 'Dauerfahrt'; Script = 'Test.ps1'; Arguments = @('-Filter', 'SL.World.010.MemoryCap', '-Game', '-TimeoutMinutes', '75'); Required = $false }
        $Steps += @{ Name = 'Leistungsgrenze'; Script = 'Test.ps1'; Arguments = @('-Filter', 'SL.Core.008.PerfRepeat', '-Game', '-Gate'); Required = $false }
    }
    if ($Repeat -gt 0) {
        $Steps += @{ Name = "Wiederholung $Repeat"; Script = 'Test.ps1'; Arguments = @('-Repeat', "$Repeat", '-TimeoutMinutes', '150'); Required = $false }
    }

    $Started = Get-Date
    $Stamp = $Started.ToString('yyyyMMdd_HHmmss')
    $SavedDir = Join-Path $ProjectFile.DirectoryName 'Saved'
    $PackDir = Join-Path $SavedDir "Protokolle/$Stamp"
    New-Item -ItemType Directory -Path $PackDir -Force | Out-Null
    # Dieselbe PowerShell wie dieses Skript, also 5.1 oder 7
    $PowerShell = (Get-Process -Id $PID).Path

    $Rows = @()
    $AllGreen = $true
    $Stopped = $false
    foreach ($Step in $Steps) {
        if ($Stopped) {
            $Rows += '{0,-8} {1}' -f 'OFFEN', $Step.Name
            continue
        }
        Write-Host ''
        Write-Host "=== $($Step.Name) ===" -ForegroundColor Cyan
        $LogFile = Join-Path $PackDir ('{0:D2}_{1}.log' -f ($Rows.Count + 1), ($Step.Name -replace '[^A-Za-z0-9.]+', '_'))
        $StepArguments = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', (Join-Path $PSScriptRoot $Step.Script),
            '-Engine', $EngineRoot, '-Project', $ProjectFile.FullName) + $Step.Arguments
        $Result = Invoke-SLTool -FilePath $PowerShell -LogFile $LogFile -Arguments $StepArguments
        $Good = $Result.ExitCode -eq 0
        $Rows += '{0,-8} {1} ({2:N1} min)' -f $(if ($Good) { 'GRÜN' } else { 'ROT' }), $Step.Name, ($Result.Seconds / 60)
        if (-not $Good) {
            $AllGreen = $false
            $Stopped = $Step.Required
        }
    }

    if ($Measure -and -not $Stopped) {
        # Fasst alle Läufe zusammen. Fehlt ein Test aus STATUS.md, ist das Ergebnis rot: So fällt ein gelöschter Test auf.
        Write-Host ''
        Write-Host '=== Gesamtbericht ===' -ForegroundColor Cyan
        $ReportDirs = @(Get-ChildItem -LiteralPath (Join-Path $SavedDir 'Automation') -Directory | Where-Object {
                $_.LastWriteTime -ge $Started -and (Test-Path -LiteralPath (Join-Path $_.FullName 'index.json')) } | ForEach-Object { $_.FullName })
        $ReportArguments = $ReportDirs + @('--out', (Join-Path $PackDir 'Gesamtbericht'), '--complete', '--status', (Join-Path $ProjectFile.DirectoryName 'Docs/STATUS.md'))
        $Good = $ReportDirs.Count -gt 0 -and (Invoke-SLPython -EngineRoot $EngineRoot -Script 'TestReport.py' -Arguments $ReportArguments) -eq 0
        $Rows += '{0,-8} {1}' -f $(if ($Good) { 'GRÜN' } else { 'ROT' }), 'Gesamtbericht'
        $AllGreen = $AllGreen -and $Good
    }

    $FileCount = 0
    foreach ($Folder in @('Logs', 'Automation', 'Messwerte', 'Crashes')) {
        $FileCount += Copy-SLResult -SavedDir $SavedDir -Folder $Folder -TargetDir $PackDir -Since $Started
    }
    $Rows | Set-Content -LiteralPath (Join-Path $PackDir 'Ergebnis.txt') -Encoding UTF8
    $ZipFile = Join-Path $SavedDir "Protokolle/Protokoll_$Stamp.zip"
    Compress-Archive -Path (Join-Path $PackDir '*') -DestinationPath $ZipFile

    Write-Host ''
    foreach ($Row in $Rows) {
        Write-Host $Row -ForegroundColor $(if ($Row.StartsWith('GRÜN')) { 'Green' } elseif ($Row.StartsWith('ROT')) { 'Red' } else { 'Yellow' })
    }
    Write-Host ''
    Write-Host "Diese Datei bitte schicken ($FileCount Protokolle): $ZipFile" -ForegroundColor Cyan
    exit $(if ($AllGreen) { 0 } else { 1 })
}
catch {
    Write-Host "FEHLER: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
