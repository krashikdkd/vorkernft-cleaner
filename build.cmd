@echo off
setlocal
cd /d "%~dp0"
where zig >nul 2>nul
if errorlevel 1 (
  echo Zig 0.14.1 is required. Add zig.exe to PATH.
  exit /b 1
)
zig rc /fo app.res app.rc
if errorlevel 1 exit /b 1
zig cc -target x86_64-windows-gnu -std=c++17 -fno-exceptions -fno-rtti -DUNICODE -D_UNICODE -O2 -Wall -Wextra -municode -Wl,--subsystem,windows -s main.cpp app.res -o vorkernft.exe -lgdi32 -lshell32 -luser32 -lole32 -lgdiplus -lshlwapi -lcomctl32 -lmsimg32
if errorlevel 1 exit /b 1
echo Built vorkernft.exe
