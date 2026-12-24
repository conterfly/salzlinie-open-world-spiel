<#
.SYNOPSIS
    Baut Salzlinie. Exitcode 0 bei Erfolg, 1 bei Fehler. Protokoll in Saved/Logs/Build.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\Build.ps1
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\Build.ps1 -Rebuild -WarningsAsErrors
#>
[CmdletBinding()]
param(
    # Engine-Hauptordner, Standard ist die Umgebungsvariable SL_ENGINE
    [string]$Engine = $env:SL_ENGINE,
    # .uproject-Datei, Standard ist Salzlinie.uproject
    [string]$Project = '',
    # Ziel, Standard ist das Editor-Ziel, bei Test und Shipping das Spielziel
    [string]$Target = '',
    [ValidateSet('Debug', 'DebugGame', 'Development', 'Test', 'Shipping')]
    [string]$Configuration = 'Development',
    [string]$LogFile = '',
    # Vollständiger Neubau
    [switch]$Rebuild,
    # Auch bei Warnungen Exitcode 1, für die Abnahme
    [switch]$WarningsAsErrors
)

$ErrorActionPreference = 'Stop'
$MaxRebuildMinutes = 25

try {
    . (Join-Path $PSScriptRoot 'SLCommon.ps1')
    Initialize-SLConsole

    $ProjectFile = Resolve-SLProject -Path $Project
    if ([string]::IsNullOrWhiteSpace($Target)) {
        $Target = $ProjectFile.BaseName
        if ($Configuration -notin @('Test', 'Shipping')) { $Target += 'Editor' }
    }
    $LogFile = New-SLLogPath -Path $LogFile -ProjectDir $ProjectFile.DirectoryName -Name "Build_${Target}_$Configuration"
    $EngineRoot = Resolve-SLEngine -Path $Engine
    Assert-SLConfiguration -EngineRoot $EngineRoot -Configuration $Configuration

    $ScriptName = if ($Rebuild) { 'Rebuild.bat' } else { 'Build.bat' }
    $Result = Invoke-SLTool -FilePath (Join-Path $EngineRoot "Engine/Build/BatchFiles/$ScriptName") -LogFile $LogFile -Arguments @(
        $Target, 'Win64', $Configuration, "-Project=$($ProjectFile.FullName)", '-WaitMutex')

    Write-Host ''
    Write-Host ('Ziel: {0} Win64 {1} | Dauer: {2:N1} s | Warnungen: {3}' -f $Target, $Configuration, $Result.Seconds, $Result.Warnings.Count)
    if ($Rebuild -and $Result.Seconds -gt $MaxRebuildMinutes * 60) {
        Write-Warning "Der Neubau dauerte länger als $MaxRebuildMinutes min."
    }
    Write-Host "Protokoll: $LogFile"

    if ($Result.ExitCode -ne 0) {
        Write-Host "BUILD FEHLGESCHLAGEN (UnrealBuildTool: $($Result.ExitCode))" -ForegroundColor Red
        $Result.Errors | Select-Object -First 10 | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }
        exit 1
    }
    if ($WarningsAsErrors -and $Result.Warnings.Count -gt 0) {
        Write-Host 'BUILD MIT WARNUNGEN, Abnahme verlangt 0' -ForegroundColor Red
        exit 1
    }
    Write-Host 'BUILD ERFOLGREICH' -ForegroundColor Green
    exit 0
}
catch {
    Write-Host "FEHLER: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
