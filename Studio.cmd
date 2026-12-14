@echo off
setlocal
cd /d "%~dp0"
set "shell=powershell.exe"
where pwsh.exe >nul 2>&1 && set "shell=pwsh.exe"
:menu
echo.
echo LastLift Studio
echo 1  Environment check
echo 2  Open UE editor
echo 3  Build and run visual tests (close UE first)
echo 4  Package and test Win64 (close UE first)
echo 5  Configure Meshy key and check read access
echo 6  Configure ElevenLabs key and check read access
echo 7  Open latest review
echo 8  Repair local tools
echo 9  Exit
echo A  Local AI studio (offline generation)
choice /c 123456789A /n /m "Select [1-9/A] "
set "action=%errorlevel%"
if "%action%"=="9" exit /b
if "%action%"=="10" "%shell%" -NoProfile -File Tools\LocalMenu.ps1
if "%action%"=="1" "%shell%" -NoProfile -File Tools\Studio.ps1 doctor
if "%action%"=="2" "%shell%" -NoProfile -File Tools\Studio.ps1 Editor
if "%action%"=="3" "%shell%" -NoProfile -Command "$ErrorActionPreference='Stop'; .\Tools\Studio.ps1 Build; .\Tools\Studio.ps1 capture"
if "%action%"=="4" "%shell%" -NoProfile -File Tools\Studio.ps1 Package
if "%action%"=="5" "%shell%" -NoProfile -Command "$ErrorActionPreference='Stop'; .\Tools\Studio.ps1 key -Provider meshy; .\Tools\Studio.ps1 probe -Provider meshy"
if "%action%"=="6" "%shell%" -NoProfile -Command "$ErrorActionPreference='Stop'; .\Tools\Studio.ps1 key -Provider elevenlabs; .\Tools\Studio.ps1 probe -Provider elevenlabs"
if "%action%"=="7" "%shell%" -NoProfile -Command "$f=Get-ChildItem Saved\Studio\Runs\*\review.jpg | Sort-Object LastWriteTime -Descending | Select-Object -First 1; if($f){Invoke-Item -LiteralPath $f.FullName}"
if "%action%"=="8" "%shell%" -NoProfile -File Tools\InstallStudio.ps1
goto menu
