@echo off
cd /d "%~dp0"
if exist DirtyProfit.exe goto run
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
where g++ >nul 2>nul || goto missing
g++ -std=c++20 -O2 src/main.cpp -o DirtyProfit.exe -lSDL2 -static-libgcc -static-libstdc++
if errorlevel 1 goto missing
copy /Y "C:\msys64\ucrt64\bin\SDL2.dll" . >nul
copy /Y "C:\msys64\ucrt64\bin\SDL3.dll" . >nul
:run
DirtyProfit.exe
if errorlevel 1 pause
exit /b
:missing
echo Open MSYS2 UCRT64 and run:
echo pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-sdl3
echo See README.md for custom MSYS2 locations.
pause
