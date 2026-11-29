@echo off
rem ============================================================
rem  TEST_308_WENIG_SPEICHER.bat - prueft Nr. 308 (Speichermeldung).
rem  Startet in DOSBox nacheinander das Original (Build\BLADEM_ORIGINAL_PROBENLOG.EXE)
rem  und die ALLES-Fassung (Build\BLADEM_FIX_ALLES.EXE), jeweils mit 250 KB weniger
rem  freiem DOS-Speicher (DOSBox-Befehl LOADFIX -250). Beide brechen gleich beim Start
rem  mit "... needs ... Byte more memory" ab. Die Zahl des Originals ist 5000 kleiner als
rem  die der ALLES-Fassung (die nennt den wirklichen Fehlbetrag).
rem  Gespielt wird dabei nicht; Spielordner und Spielstaende bleiben unberuehrt
rem  (gearbeitet wird in einem Ordner unter %%TEMP%%).
rem ============================================================
setlocal
set "HIER=%~dp0"
set "BUILD=%HIER%Build"
if not exist "%BUILD%\BLADEM_ORIGINAL_PROBENLOG.EXE" goto keinexe
if not exist "%BUILD%\BLADEM_FIX_ALLES.EXE" goto keinexe
call "%HIER%SPIELPFAD_SUCHEN.cmd"
if not defined SPIEL goto keinspiel
set "GOG=%SPIEL%"
set "T=%TEMP%\schicksalsklinge_test308"
if not exist "%T%" mkdir "%T%"
copy /y "%BUILD%\BLADEM_ORIGINAL_PROBENLOG.EXE" "%T%\ORIGINAL.EXE" >nul
copy /y "%BUILD%\BLADEM_FIX_ALLES.EXE" "%T%\ALLES.EXE" >nul
copy /y "%GOG%\SCHICK.DAT" "%T%\SCHICK.DAT" >nul
set "CONF=%T%\test308.conf"
> "%CONF%" echo [sdl]
>>"%CONF%" echo fullscreen=false
>>"%CONF%" echo [autoexec]
>>"%CONF%" echo @echo off
>>"%CONF%" echo mount C "%T%"
>>"%CONF%" echo C:
>>"%CONF%" echo cls
>>"%CONF%" echo echo 1. ORIGINAL mit 250 KB weniger Speicher:
>>"%CONF%" echo loadfix -250 ORIGINAL.EXE
>>"%CONF%" echo echo.
>>"%CONF%" echo echo 2. ALLES mit 250 KB weniger Speicher:
>>"%CONF%" echo loadfix -250 ALLES.EXE
>>"%CONF%" echo echo.
>>"%CONF%" echo echo Die Zahl bei ORIGINAL muss 5000 kleiner sein als bei ALLES. Taste druecken zum Schliessen.
>>"%CONF%" echo pause
>>"%CONF%" echo exit
cd /d "%GOG%\DOSBOX"
start "" DOSBox.exe -conf "%CONF%" -noconsole
exit /b

:keinspiel
echo Ohne den Spielordner der Schicksalsklinge (GOG) geht es nicht.
pause
exit /b

:keinexe
echo Build\BLADEM_ORIGINAL_PROBENLOG.EXE oder Build\BLADEM_FIX_ALLES.EXE fehlt. Erst PATCHEN.bat ausfuehren.
pause
exit /b
