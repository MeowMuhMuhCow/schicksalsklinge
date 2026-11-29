@echo off
rem SPIELSTAND_ANSEHEN.bat - zeigt einen Spielstand (.GAM) der Schicksalsklinge als Text: Eigenschaften (Grundwert,
rem aktueller Wert) und alle laufenden Zeitgeber je Held. Benutzen: eine .GAM-Datei auf diese Datei ziehen, oder
rem doppelklicken und den Pfad eingeben. Das Ergebnis steht zusaetzlich in einer .txt neben diesem Skript.
rem Noetig: Python 3 (python.org, beim Installieren "Add python.exe to PATH" anhaken). Der Spielstand wird nur gelesen.
setlocal
chcp 65001 >nul
set "HIER=%~dp0"
set "GAM=%~1"
if "%GAM%"=="" (
  echo Spielstaende liegen in Build\Testspielstaende_Fix_Wichtig, Build\Testspielstaende_Fix_Alles usw.
  set /p "GAM=Pfad zur .GAM-Datei (oder Datei hierher ziehen und ENTER): "
)
set "GAM=%GAM:"=%"
if not exist "%GAM%" (
  echo Datei nicht gefunden: %GAM%
  pause
  exit /b 1
)
set PYTHONIOENCODING=utf-8
where py >nul 2>nul && (py -3 "%HIER%spielstand_ansehen.py" "%GAM%" --datei) || (python "%HIER%spielstand_ansehen.py" "%GAM%" --datei)
if errorlevel 1 echo Python 3 nicht gefunden oder Fehler beim Lesen. Python von python.org installieren.
echo.
pause
