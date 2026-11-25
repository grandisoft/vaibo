@echo off
setlocal
set "MINGWDIR=C:\Users\wknet\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin"

if not exist "%MINGWDIR%\x86_64-w64-mingw32-g++.exe" (
  echo MinGW-w64 not found. Edit MINGWDIR in this file.
  exit /b 1
)

"%MINGWDIR%\windres.exe" -O coff -F pe-x86-64 -i Vaibo.rc -o Vaibo.res.o
if errorlevel 1 (
  echo Resource compilation FAILED.
  exit /b 1
)

"%MINGWDIR%\x86_64-w64-mingw32-g++.exe" -m64 -std=c++17 -O2 -mwindows -o Vaibo.exe Vaibo.cpp Vaibo.res.o -lwininet -lshell32 -lole32
if errorlevel 1 (
  echo Build FAILED.
  exit /b 1
)

echo Build OK: Vaibo.exe
