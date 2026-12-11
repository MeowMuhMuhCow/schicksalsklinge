@echo off
rem ============================================================
rem  PATCHEN.bat - erzeugt die Bugfix-Fassungen OHNE Compiler aus
rem  der eigenen SCHICKM.EXE der GOG-Fassung (Schicksalsklinge).
rem  Die Original-EXE wird nur gelesen und NICHT veraendert.
rem  Ergebnis: Build\BLADEM_FIX_WICHTIG.EXE und Build\BLADEM_FIX_ALLES.EXE,
rem  dazu Build\BLADEM_ORIGINAL_PROBENLOG.EXE (Original ohne Behebungen, nur Probenlog)
rem  und Build\BLADEM_TEST_CHANCEN.EXE (Testfassung: ALLES mit haeufigeren seltenen Ereignissen)
rem  Danach spielen mit BLADEM_FIX_WICHTIG_STARTEN.bat bzw. _ALLES_STARTEN.bat
rem  Den Spielordner findet SPIELPFAD_SUCHEN.cmd (oder fragt nach).
rem ============================================================
setlocal
title Schicksalsklinge - Bugfix-Patch
call "%~dp0SPIELPFAD_SUCHEN.cmd"
if not defined SPIEL goto keinspiel
echo Spielordner: %SPIEL%
echo.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Patch\patchen.ps1" -Spiel "%SPIEL%" -Name SCHICKM.EXE -Ziel "%~dp0Build" -Muster "BLADEM_FIX_*.ndp"
if errorlevel 1 goto fehler
if not exist "%~dp0Patch\BLADEM_ORIGINAL_PROBENLOG.ndp" goto ohne_original
echo.
echo Original mit Probenlog (keine Fehlerbehebung, nur das Probenlog):
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Patch\patchen.ps1" -Spiel "%SPIEL%" -Name SCHICKM.EXE -Ziel "%~dp0Build" -Muster "BLADEM_ORIGINAL_PROBENLOG.ndp"
if errorlevel 1 goto fehler
:ohne_original
if not exist "%~dp0Patch\BLADEM_TEST_CHANCEN.ndp" goto ohne_test
echo.
echo Testfassung (wie ALLES, seltene Ereignisse haeufiger; nur zum Pruefen):
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Patch\patchen.ps1" -Spiel "%SPIEL%" -Name SCHICKM.EXE -Ziel "%~dp0Build" -Muster "BLADEM_TEST_CHANCEN.ndp"
if errorlevel 1 goto fehler
:ohne_test
echo.
echo Spieldaten (SCHICK.DAT) mit den Korrekturen aus dem Osterpatch von NRS:
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Patch\patchen.ps1" -Spiel "%SPIEL%" -Name SCHICK.DAT -Ziel "%~dp0Build" -Muster "SCHICK.DAT.ndp"
if errorlevel 1 goto fehler
echo.
echo Jetzt spielen: BLADEM_FIX_WICHTIG_STARTEN.bat (kritische + mittlere Fehler behoben)
echo          oder: BLADEM_FIX_ALLES_STARTEN.bat   (alle behebbaren Fehler)
echo          oder: BLADEM_ORIGINAL_MIT_PROBENLOG_STARTEN.bat (Original, nur mit Probenlog)
if exist "%~dp0Build\BLADEM_TEST_CHANCEN.EXE" echo          oder: BLADEM_TEST_CHANCEN_STARTEN.bat (TESTFASSUNG: Strassenhaendler/Treborn haeufiger)
echo Teststand: im Spiel getestet (Andrean im Crystals-Forum, Rest von uns nachgeprueft) - siehe BUGFIXES.md.
echo.
pause
exit /b 0
:fehler
echo.
echo Patch nicht moeglich (siehe Meldung oben).
pause
exit /b 1
:keinspiel
echo Ohne den GOG-Spielordner geht es nicht.
pause
exit /b 1
