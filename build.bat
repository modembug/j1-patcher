@echo off
setlocal
cd /d "%~dp0"

where g++ >nul 2>nul
if errorlevel 1 (
  echo error: g++ was not found on PATH.
  exit /b 1
)

where windres >nul 2>nul
if errorlevel 1 (
  echo error: windres was not found on PATH.
  exit /b 1
)

windres app.rc -O coff -o app.res
if errorlevel 1 exit /b 1

g++ -std=c++17 -O2 -Wall -Wextra -municode -mwindows -static -static-libgcc -static-libstdc++ j1_core.cpp main_gui.cpp app.res -o j1_patcher.exe -lcomdlg32 -lcomctl32 -lgdi32 -luser32 -lkernel32
if errorlevel 1 exit /b 1

g++ -std=c++17 -O2 -Wall -Wextra -municode -static -static-libgcc -static-libstdc++ j1_core.cpp main_cli.cpp -o j1_patcher_cli.exe
if errorlevel 1 exit /b 1

if exist app.res del app.res
echo Built j1_patcher.exe and j1_patcher_cli.exe
