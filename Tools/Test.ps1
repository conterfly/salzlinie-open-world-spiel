<#
.SYNOPSIS
    Startet die Automation Tests. Exitcode 0, wenn alle Tests grün sind, sonst 1.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\Test.ps1
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\Test.ps1 -Filter SL.Core.001 -Graphics
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\Test.ps1 -Filter SL.Render.021.GpuCost -Game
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
    # Startet das Spiel mit L_M1 in 2560x1440 statt des Editors, nötig für Messflüge wie GpuCost
    [switch]$Game,
    # Der erste Start kann wegen der Shader bis 30 min dauern
    [int]$TimeoutMinutes = 45
)

$ErrorActionPreference = 'Stop'

function Read-SLTestReport {
    # Liest index.json. Fehlt die Datei, werden die Ergebnisse aus dem Log gelesen.
    param([string]$ReportDir, [string]$LogFile)

    $IndexFile = Join-Path $ReportDir 'index.json'
    if (Test-Path -LiteralPath $IndexFile) {
        $Report = Get-Content -LiteralPath $IndexFile -Raw -Encoding UTF8 | ConvertFrom-Json
        foreach ($Test in $Report.tests) {
            [pscustomobject]@{
                Name     = $Test.fullTestPath
                State    = $Test.state
                Messages = @($Test.entries | Where-Object { $_.event.type -eq 'Error' } | ForEach-Object { $_.event.message })
            }
        }
        return
    }

    Write-Warning 'index.json fehlt, Ergebnisse kommen aus dem Log.'
    if (Test-Path -LiteralPath $LogFile) {
        foreach ($Line in Get-Content -LiteralPath $LogFile -Encoding UTF8) {
            if ($Line -match 'Test Completed\. Result=\{(?<State>[^}]+)\}.*Path=\{(?<Name>[^}]+)\}') {
                [pscustomobject]@{ Name = $Matches.Name; State = $Matches.State; Messages = @() }
            }
        }
    }
}

try {
    . (Join-Path $PSScriptRoot 'SLCommon.ps1')
    Initialize-SLConsole

    $ProjectFile = Resolve-SLProject -Path $Project
    $EngineRoot = Resolve-SLEngine -Path $Engine
    $EditorExe = Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
    if (-not (Test-Path -LiteralPath $EditorExe)) { throw "UnrealEditor-Cmd.exe fehlt: $EditorExe" }

    $LfsOk = Test-SLLfs -ProjectDir $ProjectFile.DirectoryName

    $Stamp = Get-Date -Format 'yyyyMMdd_HHmmss'
    $LogFile = New-SLLogPath -Path '' -ProjectDir $ProjectFile.DirectoryName -Name 'Test'
    $ReportDir = Join-Path $ProjectFile.DirectoryName "Saved/Automation/$Stamp"
    New-Item -ItemType Directory -Path $ReportDir -Force | Out-Null

    # Eine fertige Zeichenkette, weil Unreal die Anführungszeichen genau an dieser Stelle erwartet.
    $Arguments = "`"$($ProjectFile.FullName)`" -ExecCmds=`"Automation RunTests $Filter;Quit`" -unattended -nopause -nosplash -log -stdout" +
        " -abslog=`"$LogFile`" -ReportExportPath=`"$ReportDir`""
    if ($Game) { $Arguments += ' -game -windowed -ForceRes -ResX=2560 -ResY=1440' }
    elseif (-not $Graphics) { $Arguments += ' -nullrhi' }

    Write-Host "Starte: $EditorExe $Arguments"
    $StartInfo = New-Object System.Diagnostics.ProcessStartInfo($EditorExe, $Arguments)
    $StartInfo.UseShellExecute = $false
    $StartInfo.WorkingDirectory = $ProjectFile.DirectoryName
    $Watch = [System.Diagnostics.Stopwatch]::StartNew()
    $Process = [System.Diagnostics.Process]::Start($StartInfo)
    if (-not $Process.WaitForExit($TimeoutMinutes * 60 * 1000)) {
        $Process.Kill()
        throw "Zeitgrenze von $TimeoutMinutes min überschritten, Editor beendet. Protokoll: $LogFile"
    }
    $Watch.Stop()
    $ExitCode = $Process.ExitCode

    $All = @(Read-SLTestReport -ReportDir $ReportDir -LogFile $LogFile)
    $Own = @($All | Where-Object { $_.Name -like 'SL.*' } | Sort-Object Name)
    $Foreign = @($All | Where-Object { $_.Name -notlike 'SL.*' })
    $Failed = @($Own | Where-Object { $_.State -notin @('Success', 'Passed') })

    Write-Host ''
    foreach ($Test in $Own) {
        $Good = $Test.State -in @('Success', 'Passed')
        Write-Host ('{0,-8} {1}' -f $(if ($Good) { 'GRÜN' } else { 'ROT' }), $Test.Name) -ForegroundColor $(if ($Good) { 'Green' } else { 'Red' })
        $Test.Messages | ForEach-Object { Write-Host "         $_" -ForegroundColor Red }
    }
    if ($Foreign.Count -gt 0) { Write-Host "$($Foreign.Count) Engine-Tests liefen mit und zählen nicht." }

    if (Test-Path -LiteralPath $LogFile) {
        $LogText = Get-Content -LiteralPath $LogFile -Encoding UTF8
        $LogErrors = @($LogText | Where-Object { $_ -match '^(\[[^\]]*\])*\w+: Error:' })
        Write-Host "Fehlerzeilen im Editor-Log: $($LogErrors.Count)"
        $StartLine = $LogText | Where-Object { $_ -match '\(Engine Initialization\) Total time: ([\d.]+) seconds' } | Select-Object -First 1
        if ($StartLine) { Write-Host "Startzeit laut Log: $($StartLine -replace '.*Total time: ([\d.]+) seconds.*', '$1') s" }
    }
    Write-Host ('Tests bestanden: {0}/{1} | Dauer: {2:N1} s | Editor-Exitcode: {3}' -f ($Own.Count - $Failed.Count), $Own.Count, $Watch.Elapsed.TotalSeconds, $ExitCode)
    Write-Host "Protokoll: $LogFile"
    Write-Host "Bericht: $ReportDir"

    $Reasons = @()
    if ($Own.Count -eq 0) { $Reasons += "Keine Tests mit dem Filter $Filter gefunden" }
    if ($Failed.Count -gt 0) { $Reasons += "$($Failed.Count) Tests rot" }
    if (-not $LfsOk) { $Reasons += 'LFS-Prüfung rot' }
    # Rote Engine-Tests setzen den Exitcode ebenfalls. Ohne sie deutet er auf einen Absturz hin.
    if ($ExitCode -ne 0 -and $Failed.Count -eq 0 -and $Foreign.Count -eq 0) { $Reasons += "Editor endete mit Exitcode $ExitCode" }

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
