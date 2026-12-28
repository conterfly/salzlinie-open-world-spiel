@echo off
rem Doppelklick: baut, legt Assets und Karten an, testet und packt die Protokolle in ein ZIP (Tools\Check.ps1).
rem Mit Messungen auf der Grafikkarte: Pruefen.bat -Measure
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\Check.ps1" %*
set RESULT=%ERRORLEVEL%
echo.
pause
exit /b %RESULT%
