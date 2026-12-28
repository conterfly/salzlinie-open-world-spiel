<#
.SYNOPSIS
    Startet die Automation Tests und schreibt Bericht.html und junit.xml nach Saved/Automation.
    Exitcode 0, wenn alle Tests grün sind, sonst 1.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\Test.ps1
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\Test.ps1 -Filter SL.Core.001 -Graphics
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\Test.ps1 -Filter SL.Render.021.GpuCost -Game
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\Test.ps1 -Repeat 50
#>
[CmdletBinding()]
param(
    # Engine-Hauptordner, Standard ist die Umgebungsvariable SL_ENGINE
    [string]$Engine = $env:SL_ENGINE,
    # .uproject-Datei, Standard ist Salzlinie.uproject
    [string]$Project = '',
    # Namensanfang der Tests. „SL.“ statt „SL“, damit keine Engine-Tests mitlaufen.
    [ValidatePattern('^[A-Za-z0-9_.]+$')]
    [string]$Filter = 'SL.',
    # Mit Grafikkarte statt -nullrhi, nötig für Grafiktests
    [switch]$Graphics,
    # Startet das Spiel mit L_Veyara in 2560x1440 statt des Editors, nötig für Messungen wie GpuCost und Drive250
    [switch]$Game,
    # Vergleicht die Messroute danach mit den Leistungsgrenzen, nur mit -Filter SL.Core.008.PerfRepeat -Game
    [switch]$Gate,
    # Startet jeden Test so oft hintereinander und meldet wackelnde Tests
    [ValidateRange(0, 1000)]
    [int]$Repeat = 0,
    # Der erste Start kann wegen der Shader bis 30 min dauern
    [int]$TimeoutMinutes = 45
)

$ErrorActionPreference = 'Stop'

try {
    . (Join-Path $PSScriptRoot 'SLCommon.ps1')
    Initialize-SLConsole

    $ProjectFile = Resolve-SLProject -Path $Project
    $EngineRoot = Resolve-SLEngine -Path $Engine

    $LfsOk = Test-SLLfs -ProjectDir $ProjectFile.DirectoryName

    $Stamp = Get-Date -Format 'yyyyMMdd_HHmmss'
    $LogFile = New-SLLogPath -Path '' -ProjectDir $ProjectFile.DirectoryName -Name 'Test'
    $ReportDir = Join-Path $ProjectFile.DirectoryName "Saved/Automation/$Stamp"
    New-Item -ItemType Directory -Path $ReportDir -Force | Out-Null

    $ExtraArguments = "-ReportExportPath=`"$ReportDir`""
    if ($Game) { $ExtraArguments += ' -game -windowed -ForceRes -ResX=2560 -ResY=1440' }
    elseif (-not $Graphics) { $ExtraArguments += ' -nullrhi' }
    $Started = Get-Date
    $Commands = if ($Repeat -gt 0) { "sl.Test.Repeat $Filter $Repeat Quit" } else { "Automation RunTests $Filter;Quit" }
    $OldPlan = if ($Game) { Set-SLPowerPlan -Plan 'SCHEME_MIN' } else { '' }
    try {
        $Run = Invoke-SLEditor -EngineRoot $EngineRoot -ProjectFile $ProjectFile -Commands $Commands `
            -ExtraArguments $ExtraArguments -LogFile $LogFile -TimeoutMinutes $TimeoutMinutes
    }
    finally {
        if ($OldPlan) { Set-SLPowerPlan -Plan $OldPlan | Out-Null }
    }
    $ExitCode = $Run.ExitCode

    Write-Host ''
    $Reasons = @()
    if ($Repeat -gt 0) {
        $RepeatFile = Join-Path $ProjectFile.DirectoryName 'Saved/Messwerte/008_Automatische-Tests/Wiederholungen.csv'
        if (-not (Test-Path -LiteralPath $RepeatFile) -or (Get-Item -LiteralPath $RepeatFile).LastWriteTime -lt $Started) {
            throw "Der Editor hat die Wiederholungen nicht beendet. Protokoll: $LogFile"
        }
        $ReportCode = Invoke-SLPython -EngineRoot $EngineRoot -Script 'TestReport.py' -Arguments @('--repeats', $RepeatFile, '--out', $ReportDir, '--exitcode', "$ExitCode")
    }
    else {
        $ReportArguments = @($ReportDir, '--log', $LogFile, '--exitcode', "$ExitCode")
        # Nur der volle Lauf kann sagen, ob ein Modul ohne Tests ist.
        if ($Filter -eq 'SL.' -and -not $Game) { $ReportArguments += @('--status', (Join-Path $ProjectFile.DirectoryName 'Docs/STATUS.md')) }
        $ReportCode = Invoke-SLPython -EngineRoot $EngineRoot -Script 'TestReport.py' -Arguments $ReportArguments
    }
    if ($ReportCode -ne 0) { $Reasons += 'Bericht rot' }
    if ($Gate) {
        $RouteDir = Join-Path $ProjectFile.DirectoryName 'Saved/Messwerte/008_Automatische-Tests/Route'
        if ((Invoke-SLPython -EngineRoot $EngineRoot -Script 'PerfGate.py' -Arguments @($RouteDir, '--graphics')) -ne 0) { $Reasons += 'Leistungsgrenze' }
    }

    if (Test-Path -LiteralPath $LogFile) {
        $LogText = Get-Content -LiteralPath $LogFile -Encoding UTF8
        $LogErrors = @($LogText | Where-Object { $_ -match '^(\[[^\]]*\])*\w+: Error:' })
        Write-Host "Fehlerzeilen im Editor-Log: $($LogErrors.Count)"
        $StartLine = $LogText | Where-Object { $_ -match '\(Engine Initialization\) Total time: ([\d.]+) seconds' } | Select-Object -First 1
        if ($StartLine) { Write-Host "Startzeit laut Log: $($StartLine -replace '.*Total time: ([\d.]+) seconds.*', '$1') s" }
    }
    Write-Host ('Dauer: {0:N1} s | Editor-Exitcode: {1}' -f $Run.Seconds, $ExitCode)
    Write-Host "Protokoll: $LogFile"

    if (-not $LfsOk) { $Reasons += 'LFS-Prüfung rot' }
    if ($Reasons.Count -gt 0) {
        Write-Host "TESTLAUF ROT: $($Reasons -join ', ')" -ForegroundColor Red
        exit 1
    }
    Write-Host 'TESTLAUF GRÜN' -ForegroundColor Green
    exit 0
}
catch {
    Write-Host "FEHLER: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
