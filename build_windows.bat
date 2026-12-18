@echo off
setlocal
rem ==========================================================================
rem  Echoflex (NINE HANDS | DSP) - compilation locale du VST3 sous Windows
rem  Usage : double-clic, ou   build_windows.bat "C:\dossier\de\destination"
rem  Sans argument, le VST3 est copie dans C:\Program Files\Common Files\VST3
rem  (lancer alors le script en tant qu'administrateur).
rem ==========================================================================
cd /d "%~dp0"

set "DEST=%~1"
if "%DEST%"=="" set "DEST=%CommonProgramFiles%\VST3"

where cmake >nul 2>nul || (echo [ERREUR] CMake introuvable : installer CMake 3.22+ ^(cmake.org^) et cocher "Add to PATH". & pause & exit /b 1)

rem JUCE 8.0.15 : dossier JUCE a cote de ce script (ou variable JUCE_DIR), sinon telechargement automatique (git requis)
set "JUCEOPT="
if exist "%~dp0JUCE\CMakeLists.txt" set "JUCEOPT=-DFETCHCONTENT_SOURCE_DIR_JUCE=%~dp0JUCE"
if not "%JUCE_DIR%"=="" set "JUCEOPT=-DFETCHCONTENT_SOURCE_DIR_JUCE=%JUCE_DIR%"
if "%JUCEOPT%"=="" (where git >nul 2>nul || (echo [ERREUR] Git introuvable : installer Git ou placer JUCE 8.0.15 dans un dossier "JUCE" a cote de ce script. & pause & exit /b 1))

echo.
echo === Configuration (Visual Studio 2022, x64) ===
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 %JUCEOPT% || (echo [ERREUR] Configuration impossible : Visual Studio 2022 avec "Developpement Desktop en C++" est-il installe ? & pause & exit /b 1)

echo.
echo === Compilation (Release) ===
cmake --build build --config Release --target Echoflex_VST3 --parallel || (echo [ERREUR] La compilation a echoue. & pause & exit /b 1)

set "OUTVST=build\Echoflex_artefacts\Release\VST3\Echoflex.vst3"
if not exist "%OUTVST%" (echo [ERREUR] Echoflex.vst3 introuvable apres compilation. & pause & exit /b 1)

echo.
echo === Installation dans "%DEST%" ===
if not exist "%DEST%" mkdir "%DEST%"
if exist "%DEST%\Echoflex.vst3" rmdir /s /q "%DEST%\Echoflex.vst3"
xcopy /e /i /q /y "%OUTVST%" "%DEST%\Echoflex.vst3" >nul || (echo [ERREUR] Copie impossible : relancer en administrateur ou choisir un autre dossier. & pause & exit /b 1)

echo.
echo Done : "%DEST%\Echoflex.vst3"
echo Relancer l'analyse des plugins dans Reaper ^(Options ^> Preferences ^> Plug-ins ^> VST ^> Re-scan^).
pause
