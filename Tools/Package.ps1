<#
.SYNOPSIS
    Baut ein Win64-Paket, misst Größe und Startzeit. Exitcode 0 bei Erfolg, sonst 1.
.EXAMPLE
    powershell -ExecutionPolicy Bypass -File Tools\Package.ps1
#>
[CmdletBinding()]
param(
    # Engine-Hauptordner, Standard ist die Umgebungsvariable SL_ENGINE
    [string]$Engine = $env:SL_ENGINE,
    # .uproject-Datei, Standard ist Salzlinie.uproject
    [string]$Project = '',
    [ValidateSet('Development', 'Test', 'Shipping')]
    [string]$Configuration = 'Development',
    # Zielordner, Standard ist ein neuer Ordner in Saved/Packages
    [string]$OutputDir = '',
    # Karte, die beim Start geladen sein muss
    [string]$Map = '/Game/SL/World/L_M1',
    [double]$MaxSizeGB = 3,
    [double]$MaxStartSeconds = 20,
    [switch]$SkipStartTest
)

$ErrorActionPreference = 'Stop'
# Messwerte dürfen laut Master 1.4 um 5 % abweichen.
$Tolerance = 1.05

function Measure-SLStart {
    # Startet das Paket und misst die Zeit, bis das Log die geladene Karte meldet.
    param([string]$GameExe, [string]$MapName, [string]$LogFile, [double]$TimeoutSeconds)

    $StartInfo = New-Object System.Diagnostics.ProcessStartInfo($GameExe, "-windowed -ResX=1280 -ResY=720 -unattended -nosplash -abslog=`"$LogFile`"")
    $StartInfo.UseShellExecute = $false
    $StartInfo.WorkingDirectory = Split-Path -Parent $GameExe
    $Pattern = 'seconds to LoadMap\(' + [regex]::Escape($MapName)
    $Watch = [System.Diagnostics.Stopwatch]::StartNew()
    $Process = [System.Diagnostics.Process]::Start($StartInfo)
    try {
        while ($Watch.Elapsed.TotalSeconds -lt $TimeoutSeconds) {
            if (Test-Path -LiteralPath $LogFile) {
                # Das Spiel hält die Datei offen, daher mit Schreibfreigabe lesen.
                $Stream = New-Object System.IO.FileStream($LogFile, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, [System.IO.FileShare]::ReadWrite)
                try { $Text = (New-Object System.IO.StreamReader($Stream)).ReadToEnd() } finally { $Stream.Dispose() }
                if ($Text -match $Pattern) { return $Watch.Elapsed.TotalSeconds }
            }
            if ($Process.HasExited) { throw "Das Spiel endete vor dem Laden der Karte, Exitcode $($Process.ExitCode). Log: $LogFile" }
            Start-Sleep -Milliseconds 100
        }
        throw "Karte $MapName nach $TimeoutSeconds s nicht geladen. Log: $LogFile"
    }
    finally {
        if (-not $Process.HasExited) { $Process.Kill() }
    }
}

try {
    . (Join-Path $PSScriptRoot 'SLCommon.ps1')
    Initialize-SLConsole

    $ProjectFile = Resolve-SLProject -Path $Project
    $EngineRoot = Resolve-SLEngine -Path $Engine
    Assert-SLConfiguration -EngineRoot $EngineRoot -Configuration $Configuration

    $MapFile = Join-Path $ProjectFile.DirectoryName ($Map -replace '^/Game/', 'Content/')
    if (-not (Test-Path -LiteralPath "$MapFile.umap")) {
        throw "Karte fehlt: $MapFile.umap. Im Editor: File > New Level > Open World, speichern als $Map"
    }

    $Name = "Package_$Configuration"
    if ([string]::IsNullOrWhiteSpace($OutputDir)) {
        $OutputDir = Join-Path $ProjectFile.DirectoryName ('Saved/Packages/{0}_{1}' -f $Configuration, (Get-Date -Format 'yyyyMMdd_HHmmss'))
    }
    $OutputDir = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputDir)
    if ((Test-Path -LiteralPath $OutputDir) -and @(Get-ChildItem -LiteralPath $OutputDir -Force).Count -gt 0) {
        throw "Der Zielordner ist nicht leer, die Größenmessung wäre falsch: $OutputDir"
    }

    $LogFile = New-SLLogPath -Path '' -ProjectDir $ProjectFile.DirectoryName -Name $Name
    $Result = Invoke-SLTool -FilePath (Join-Path $EngineRoot 'Engine/Build/BatchFiles/RunUAT.bat') -LogFile $LogFile -Arguments @(
        'BuildCookRun', "-project=$($ProjectFile.FullName)", '-noP4', '-platform=Win64', "-clientconfig=$Configuration",
        '-build', '-cook', '-stage', '-pak', '-iostore', '-prereqs', '-archive', "-archivedirectory=$OutputDir", '-unattended', '-utf8output')

    Write-Host ''
    Write-Host "Protokoll: $LogFile"
    if ($Result.ExitCode -ne 0) {
        Write-Host "PAKET FEHLGESCHLAGEN (AutomationTool: $($Result.ExitCode))" -ForegroundColor Red
        $Result.Errors | Select-Object -First 10 | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }
        exit 1
    }

    $Suffix = if ($Configuration -eq 'Development') { '' } else { "-Win64-$Configuration" }
    $GameExe = Join-Path $OutputDir "Windows/$($ProjectFile.BaseName)/Binaries/Win64/$($ProjectFile.BaseName)$Suffix.exe"
    if (-not (Test-Path -LiteralPath $GameExe)) { throw "Spieldatei fehlt im Paket: $GameExe" }

    $Reasons = @()
    $SizeGB = (Get-ChildItem -LiteralPath $OutputDir -Recurse -File | Measure-Object -Property Length -Sum).Sum / 1GB
    Write-Host ('Paket: {0} | Größe: {1:N2} GB (max. {2} GB) | Dauer: {3:N0} s | Warnungen: {4}' -f $OutputDir, $SizeGB, $MaxSizeGB, $Result.Seconds, $Result.Warnings.Count)
    if ($SizeGB -gt $MaxSizeGB * $Tolerance) { $Reasons += 'Paket zu groß' }

    if ($SkipStartTest) {
        Write-Host 'Startzeit: nicht gemessen (-SkipStartTest)'
    }
    elseif ($Configuration -eq 'Shipping') {
        Write-Host 'Startzeit: nicht gemessen, Shipping schreibt kein Log. Mit Development messen.'
    }
    else {
        $GameLog = Join-Path (Split-Path -Parent $LogFile) ('{0}_Start.log' -f [System.IO.Path]::GetFileNameWithoutExtension($LogFile))
        $StartSeconds = Measure-SLStart -GameExe $GameExe -MapName $Map -LogFile $GameLog -TimeoutSeconds ([math]::Max(120, $MaxStartSeconds * 6))
        Write-Host ('Startzeit bis {0}: {1:N1} s (max. {2} s)' -f $Map, $StartSeconds, $MaxStartSeconds)
        if ($StartSeconds -gt $MaxStartSeconds * $Tolerance) { $Reasons += 'Start zu langsam' }
    }

    if ($Reasons.Count -gt 0) {
        Write-Host "PAKET ROT: $($Reasons -join ', ')" -ForegroundColor Red
        exit 1
    }
    Write-Host 'PAKET GRÜN' -ForegroundColor Green
    exit 0
}
catch {
    Write-Host "FEHLER: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
