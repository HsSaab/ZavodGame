@echo off
setlocal
cd /d "%~dp0"
set "GAME=DirtyProfit-0.3"
set "DP_ZIP=downloads\DirtyProfit-0.3-Windows-x64.zip"
if exist "%GAME%\DirtyProfit.exe" goto launch
if not exist "%DP_ZIP%" goto missing
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; $p=$env:DP_ZIP; if((Get-FileHash -LiteralPath $p).Hash -ne ((Get-Content -LiteralPath ($p+'.sha256')) -split ' ')[0]){throw 'Wrong checksum'}; Expand-Archive -LiteralPath $p -DestinationPath $env:GAME"
if errorlevel 1 goto missing
:launch
if not exist "%GAME%\SDL2.dll" goto missing
if not exist "%GAME%\assets\yard.rgb" goto missing
start "" /D "%CD%\%GAME%" "%CD%\%GAME%\DirtyProfit.exe"
exit /b
:missing
echo Please extract the entire downloads\DirtyProfit-0.3-Windows-x64.zip
echo into a new folder. Then open DirtyProfit.exe directly.
pause
exit /b 1
