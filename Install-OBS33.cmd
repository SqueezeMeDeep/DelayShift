@echo off
setlocal EnableExtensions DisableDelayedExpansion
title DelayShift 0.7.0 - OBS Studio 33.0.x
cd /d "%~dp0" || goto :extract
echo DelayShift 0.7.0 beta for OBS Studio 33.0.x on Windows x64
if not exist "bin\64bit\DelayShift.dll" goto :extract
if not exist "dock.html" goto :extract
if not exist "media\2560x1440-60-hevc.clock" goto :extract
set "FC=%SystemRoot%\System32\fc.exe"
if not exist "%FC%" goto :failed
"%SystemRoot%\System32\tasklist.exe" /fi "imagename eq obs64.exe" 2>nul | "%SystemRoot%\System32\find.exe" /i "obs64.exe" >nul
if not errorlevel 1 goto :running
set "ROOT=%ProgramData%\obs-studio"
if /i not "%~1"=="portable" goto :stage
set "ROOT="
set /p "ROOT=Paste the portable OBS folder containing bin and press Enter: "
if not defined ROOT goto :invalid
set "ROOT=%ROOT:"=%"
if not exist "%ROOT%\bin\64bit\obs64.exe" goto :invalid
:stage
set "DEST=%ROOT%\plugins\DelayShift"
set "STAGE=%ROOT%\DelayShift-stage-%RANDOM%-%RANDOM%"
set "BACKUP=%ROOT%\DelayShift-backup-%RANDOM%-%RANDOM%"
echo Installing to "%DEST%"
if not exist "%ROOT%\plugins\" mkdir "%ROOT%\plugins" || goto :failed
if exist "%STAGE%" goto :failed
if exist "%BACKUP%" goto :failed
mkdir "%STAGE%\data\media" || goto :failed
copy /b /y "bin\64bit\DelayShift.dll" "%STAGE%\DelayShift.dll" >nul || goto :failed
"%FC%" /b "bin\64bit\DelayShift.dll" "%STAGE%\DelayShift.dll" >nul || goto :failed
copy /b /y "dock.html" "%STAGE%\data\dock.html" >nul || goto :failed
"%FC%" /b "dock.html" "%STAGE%\data\dock.html" >nul || goto :failed
echo Checking all 19 countdown formats...
for %%F in (1920x1080-60 1280x720-60 2560x1440-60-hevc 852x480-30 854x480-30 640x360-30 284x160-30 1920x1080-30 1280x720-30 2560x1440-60 2560x1440-30 1080x1920-60 720x1280-60 1080x1920-30 720x1280-30 1664x936-60 1664x936-30 1536x864-60 1536x864-30) do (
    if not exist "media\%%F.clock" goto :extract
    copy /b /y "media\%%F.clock" "%STAGE%\data\media\%%F.clock" >nul || goto :failed
    "%FC%" /b "media\%%F.clock" "%STAGE%\data\media\%%F.clock" >nul || goto :failed
)
if not exist "%DEST%\" goto :install
move /y "%DEST%" "%BACKUP%" >nul || goto :failed
echo Previous plugin saved in "%BACKUP%"
:install
move /y "%STAGE%" "%DEST%" >nul || goto :restore
echo Installed. Open OBS, then Tools - DelayShift - Copy dock URL.
echo Add the URL in Docks - Custom Browser Docks. Keep it private.
pause
exit /b 0
:restore
if exist "%BACKUP%\" (
    move /y "%BACKUP%" "%DEST%" >nul || goto :manual
    echo Previous installation restored.
)
goto :failed
:manual
echo Keep OBS closed. Restore "%BACKUP%" to "%DEST%".
goto :failed
:running
echo Please stop streaming and close OBS before installing.
goto :quit
:extract
echo Extract the complete Windows release ZIP first. The source ZIP cannot install the plugin.
goto :quit
:invalid
echo Could not find bin\64bit\obs64.exe in the folder you entered.
goto :quit
:failed
echo Installation failed. Check permissions and free disk space.
if defined STAGE echo Check the temporary folder "%STAGE%".
:quit
pause
exit /b 1
