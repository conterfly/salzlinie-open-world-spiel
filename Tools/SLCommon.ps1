# Gemeinsame Funktionen aller Skripte in diesem Ordner.
# Läuft in Windows PowerShell 5.1 und PowerShell 7. Datei als UTF-8 mit BOM speichern,
# sonst liest PowerShell 5.1 die Umlaute falsch.

# Fehler- und Warnzeilen von MSVC, Linker, UnrealHeaderTool, UnrealBuildTool und AutomationTool
$script:SLErrorPattern = '(?i)(:\s*(fatal\s+)?error\b|^\s*error\b)'
$script:SLWarningPattern = '(?i)(:\s*warning\b|^\s*warning\b)'

function Initialize-SLConsole {
    # Unreal-Werkzeuge schreiben UTF-8. Ohne Konsole (z. B. aus einem Test) schlägt das Setzen fehl.
    try { [Console]::OutputEncoding = New-Object System.Text.UTF8Encoding($false) } catch { }
}

function Find-SLEngine {
    # Sucht die mit dem Epic Games Launcher installierte Engine 5.9. Ohne Treffer leer.
    $Key = 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.9'
    $Installed = Get-ItemProperty -Path $Key -Name 'InstalledDirectory' -ErrorAction SilentlyContinue
    if ($Installed) { return $Installed.InstalledDirectory }
    if ($env:ProgramFiles) {
        $Default = Join-Path $env:ProgramFiles 'Epic Games\UE_5.9'
        if (Test-Path -LiteralPath $Default) { return $Default }
    }
    return ''
}

function Resolve-SLEngine {
    # Liefert den Engine-Hauptordner, z. B. C:\Program Files\Epic Games\UE_5.9
    param([string]$Path)

    if ([string]::IsNullOrWhiteSpace($Path)) { $Path = Find-SLEngine }
    if ([string]::IsNullOrWhiteSpace($Path)) {
        throw 'Unreal Engine 5.9 nicht gefunden. Einmalig setzen: setx SL_ENGINE "C:\Program Files\Epic Games\UE_5.9", danach ein neues Terminal öffnen.'
    }

    $Root = $Path.Trim().Trim('"').TrimEnd('\', '/')
    # Auch der Unterordner „Engine“ wird akzeptiert.
    if (-not (Test-Path -LiteralPath (Join-Path $Root 'Engine/Build/BatchFiles/Build.bat')) -and
        (Test-Path -LiteralPath (Join-Path $Root 'Build/BatchFiles/Build.bat'))) {
        $Root = Split-Path -Parent $Root
    }
    if (-not (Test-Path -LiteralPath (Join-Path $Root 'Engine/Build/BatchFiles/Build.bat'))) {
        throw "Keine Unreal Engine gefunden unter: $Root"
    }
    if (-not (Test-Path -LiteralPath (Join-Path $Root 'Engine/Source/Runtime/Core/Public/CoreMinimal.h'))) {
        throw 'Der Engine fehlt der Quellcode. Im Epic Games Launcher bei Version 5.9 unter Optionen „Engine Source“ nachinstallieren.'
    }

    $VersionFile = Join-Path $Root 'Engine/Build/Build.version'
    if (Test-Path -LiteralPath $VersionFile) {
        $Version = Get-Content -LiteralPath $VersionFile -Raw -Encoding UTF8 | ConvertFrom-Json
        $Text = '{0}.{1}.{2}' -f $Version.MajorVersion, $Version.MinorVersion, $Version.PatchVersion
        Write-Host "Engine: $Text ($Root)"
        if ($Version.MajorVersion -ne 5 -or $Version.MinorVersion -ne 9) {
            Write-Warning "Das Projekt ist für Unreal Engine 5.9 festgelegt, gefunden wurde $Text."
        }
    }
    return $Root
}

function Resolve-SLProject {
    # Ohne Angabe gilt die .uproject-Datei im Hauptordner des Repositorys.
    param([string]$Path)

    if ([string]::IsNullOrWhiteSpace($Path)) {
        $Path = Join-Path (Split-Path -Parent $PSScriptRoot) 'Salzlinie.uproject'
    }
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) {
        throw "Projektdatei nicht gefunden: $Path"
    }
    $File = Get-Item -LiteralPath $Path
    if ($File.FullName -match '[^\x21-\x7E]') {
        Write-Warning "Der Projektpfad enthält Leerzeichen oder Umlaute. Das stört manche Werkzeuge: $($File.FullName)"
    }
    return $File
}

function Assert-SLConfiguration {
    # Die Launcher-Engine enthält keine Bibliotheken für Debug und Test.
    param([string]$EngineRoot, [string]$Configuration)

    $IsInstalled = Test-Path -LiteralPath (Join-Path $EngineRoot 'Engine/Build/InstalledBuild.txt')
    if ($IsInstalled -and $Configuration -in @('Debug', 'Test')) {
        throw "Die Konfiguration $Configuration braucht eine Engine aus dem Quellcode. Mit der Launcher-Engine Development oder Shipping verwenden."
    }
}

function New-SLLogPath {
    param([string]$Path, [string]$ProjectDir, [string]$Name)

    if ([string]::IsNullOrWhiteSpace($Path)) {
        $Path = Join-Path $ProjectDir ('Saved/Logs/Build/{0}_{1}.log' -f $Name, (Get-Date -Format 'yyyyMMdd_HHmmss'))
    }
    $Path = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Path)
    New-Item -ItemType Directory -Path (Split-Path -Parent $Path) -Force | Out-Null
    return $Path
}

function Resolve-SLPython {
    # Die Engine bringt ihr eigenes Python mit, eine Installation ist nicht nötig.
    param([string]$EngineRoot)

    $Bundled = Join-Path $EngineRoot 'Engine/Binaries/ThirdParty/Python3/Win64/python.exe'
    if (Test-Path -LiteralPath $Bundled) { return $Bundled }
    $Installed = Get-Command python3, python -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($Installed) { return $Installed.Source }
    throw "Python fehlt: $Bundled"
}

function Invoke-SLPython {
    # Startet ein Python-Skript aus diesem Ordner, zeigt die Ausgabe an und liefert den Exitcode.
    param([string]$EngineRoot, [string]$Script, [string[]]$Arguments)

    # Mit „Stop“ bricht PowerShell 5.1 ab, sobald Python etwas nach stderr schreibt.
    $ErrorActionPreference = 'Continue'
    & (Resolve-SLPython -EngineRoot $EngineRoot) (Join-Path $PSScriptRoot $Script) @Arguments 2>&1 | ForEach-Object {
        $Line = "$_"
        $Color = if ($Line -match '^(ROT|FEHLER|LEISTUNG ROT| {9}\S)') { 'Red' } elseif ($Line -match '^(GRÜN|LEISTUNG GRÜN)') { 'Green' }
            elseif ($Line -match '^WACKELT') { 'Yellow' } else { 'Gray' }
        Write-Host $Line -ForegroundColor $Color
    }
    return $LASTEXITCODE
}

function Invoke-SLTool {
    # Startet ein Engine-Skript, zeigt die Ausgabe an und schreibt sie zeilenweise ins Protokoll.
    param([string]$FilePath, [string[]]$Arguments, [string]$LogFile)

    # Mit „Stop“ bricht PowerShell 5.1 ab, sobald das Werkzeug etwas nach stderr schreibt.
    $ErrorActionPreference = 'Continue'
    $Errors = New-Object 'System.Collections.Generic.List[string]'
    $Warnings = New-Object 'System.Collections.Generic.List[string]'
    $Watch = [System.Diagnostics.Stopwatch]::StartNew()
    $Writer = New-Object System.IO.StreamWriter($LogFile, $false, (New-Object System.Text.UTF8Encoding($true)))
    $Writer.AutoFlush = $true
    try {
        $Writer.WriteLine("Befehl: $FilePath $($Arguments -join ' ')")
        $Writer.WriteLine("Beginn: $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')")
        & $FilePath @Arguments 2>&1 | ForEach-Object {
            $Line = "$_"
            $Writer.WriteLine($Line)
            if ($Line -match $script:SLErrorPattern) {
                if (-not $Errors.Contains($Line)) { $Errors.Add($Line) }
                Write-Host $Line -ForegroundColor Red
            }
            elseif ($Line -match $script:SLWarningPattern) {
                if (-not $Warnings.Contains($Line)) { $Warnings.Add($Line) }
                Write-Host $Line -ForegroundColor Yellow
            }
            else {
                Write-Host $Line
            }
        }
        $ExitCode = $LASTEXITCODE
        $Watch.Stop()
        $Writer.WriteLine("Ende: Exitcode $ExitCode nach $([math]::Round($Watch.Elapsed.TotalSeconds, 1)) s, $($Errors.Count) Fehlerzeilen, $($Warnings.Count) Warnungen")
    }
    finally {
        $Writer.Dispose()
    }

    return [pscustomobject]@{
        ExitCode = $ExitCode
        Seconds  = $Watch.Elapsed.TotalSeconds
        Errors   = $Errors.ToArray()
        Warnings = $Warnings.ToArray()
    }
}

function Invoke-SLCommandlet {
    # Startet ein Editor-Commandlet ohne Fenster. Success gilt nur, wenn die Schlusszeile im Protokoll steht:
    # Ein unbekanntes Commandlet beendet den Editor sonst unbemerkt.
    # -Graphics erlaubt dem Commandlet die Grafikkarte, nötig für Fernmodelle.
    param([string]$Engine, [string]$Project, [string]$Name, [string[]]$Arguments = @(), [string]$SummaryPattern, [switch]$Graphics)

    $ProjectFile = Resolve-SLProject -Path $Project
    $EngineRoot = Resolve-SLEngine -Path $Engine
    $EditorExe = Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
    if (-not (Test-Path -LiteralPath $EditorExe)) { throw "UnrealEditor-Cmd.exe fehlt: $EditorExe" }

    $LogFile = New-SLLogPath -Path '' -ProjectDir $ProjectFile.DirectoryName -Name $Name
    $AllArguments = @($ProjectFile.FullName, "-run=$Name") + $Arguments +
        @('-unattended', '-nopause', '-nosplash', $(if ($Graphics) { '-AllowCommandletRendering' } else { '-nullrhi' }), '-stdout', '-FullStdOutLogOutput')
    $Result = Invoke-SLTool -FilePath $EditorExe -LogFile $LogFile -Arguments $AllArguments

    $Summary = Get-Content -LiteralPath $LogFile -Encoding UTF8 |
        Where-Object { $_ -match $SummaryPattern } | Select-Object -Last 1

    Write-Host ''
    Write-Host "Protokoll: $LogFile"
    return [pscustomobject]@{
        Success  = ($Result.ExitCode -eq 0) -and [bool]$Summary
        ExitCode = $Result.ExitCode
        Summary  = if ($Summary) { [regex]::Match($Summary, $SummaryPattern).Value } else { '' }
        Errors   = $Result.Errors
    }
}

function Invoke-SLEditor {
    # Startet den ganzen Editor, führt Konsolenbefehle aus und wartet auf sein Ende. Liefert Exitcode und Dauer.
    param([string]$EngineRoot, [System.IO.FileInfo]$ProjectFile, [string]$Commands, [string]$ExtraArguments = '',
        [string]$LogFile, [int]$TimeoutMinutes)

    $EditorExe = Join-Path $EngineRoot 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
    if (-not (Test-Path -LiteralPath $EditorExe)) { throw "UnrealEditor-Cmd.exe fehlt: $EditorExe" }

    # Eine fertige Zeichenkette, weil Unreal die Anführungszeichen genau an dieser Stelle erwartet.
    $Arguments = "`"$($ProjectFile.FullName)`" -ExecCmds=`"$Commands`" -unattended -nopause -nosplash -log -stdout" +
        " -abslog=`"$LogFile`" $ExtraArguments".TrimEnd()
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
    return [pscustomobject]@{
        ExitCode = $Process.ExitCode
        Seconds  = $Watch.Elapsed.TotalSeconds
    }
}

function Set-SLPowerPlan {
    # Wechselt den Energieplan von Windows, denn im Sparmodus schwanken Messwerte. Liefert den bisherigen Plan zum Zurückstellen.
    # SCHEME_MIN heißt bei powercfg „Höchstleistung“. Fehlt der Plan auf einem Laptop, bleibt alles, wie es ist.
    param([string]$Plan)

    if (-not (Get-Command powercfg -ErrorAction SilentlyContinue)) { return '' }
    $ErrorActionPreference = 'Continue'
    $Old = [regex]::Match("$(powercfg /getactivescheme 2>$null)", '[0-9a-fA-F-]{36}').Value
    powercfg /setactive $Plan 2>$null | Out-Null
    if ($LASTEXITCODE -ne 0) {
        Write-Warning "Energieplan $Plan nicht verfügbar. Messwerte können schwanken."
        return ''
    }
    return $Old
}

function Test-SLLfs {
    # Prüft, ob Git LFS alle .uasset- und .umap-Dateien erfasst und die Dateisperre gesetzt ist.
    param([string]$ProjectDir)

    if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
        Write-Warning 'git nicht gefunden, LFS-Prüfung entfällt.'
        return $true
    }

    $ErrorActionPreference = 'Continue'
    git -C $ProjectDir rev-parse --is-inside-work-tree 2>$null | Out-Null
    if ($LASTEXITCODE -ne 0) {
        Write-Warning 'Kein Git-Repository (z. B. aus einem ZIP entpackt), LFS-Prüfung entfällt.'
        return $true
    }

    $Ok = $true
    foreach ($Sample in @('Content/Probe.uasset', 'Content/Probe.umap')) {
        $Attributes = @(git -C $ProjectDir check-attr filter lockable -- $Sample 2>$null) -join "`n"
        if ($Attributes -notmatch 'filter: lfs' -or $Attributes -notmatch 'lockable: set') {
            Write-Host "FEHLER: .gitattributes erfasst $Sample nicht mit LFS und Dateisperre." -ForegroundColor Red
            $Ok = $false
        }
    }

    git -C $ProjectDir lfs version 2>$null | Out-Null
    if ($LASTEXITCODE -ne 0) {
        Write-Host 'FEHLER: Git LFS ist nicht installiert. Installieren und einmal „git lfs install“ ausführen.' -ForegroundColor Red
        return $false
    }

    # core.quotepath=false, damit Umlaute in beiden Listen gleich geschrieben sind
    $Assets = @(git -C $ProjectDir -c core.quotepath=false ls-files -- '*.uasset' '*.umap' 2>$null)
    $Tracked = @(git -C $ProjectDir -c core.quotepath=false lfs ls-files --name-only 2>$null)
    $Missing = @($Assets | Where-Object { $_ -notin $Tracked })
    Write-Host "Git LFS: $($Assets.Count - $Missing.Count) von $($Assets.Count) .uasset- und .umap-Dateien erfasst"
    foreach ($File in $Missing) {
        Write-Host "FEHLER: ohne LFS eingecheckt: $File" -ForegroundColor Red
        $Ok = $false
    }
    return $Ok
}
