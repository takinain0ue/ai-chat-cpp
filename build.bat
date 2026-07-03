@echo off
echo ========================
echo   AI Chat - Build Script
echo ========================
echo.

REM Add MinGW to PATH so cc1plus.exe finds its DLLs
set "PATH=D:\CLion 2026.1.3\bin\mingw\bin;%PATH%"

set GPP=D:\CLion 2026.1.3\bin\mingw\bin\g++.exe
set SRC=src\main.cpp
set OUT=ai-chat.exe

echo Compiling...
"%GPP%" -std=c++17 -O2 -static -Isrc "%SRC%" -o "%OUT%" -lwinhttp -lws2_32

if %ERRORLEVEL% == 0 (
    echo.
    echo [OK] Build successful!
    echo.
    echo Run: ai-chat.exe
) else (
    echo.
    echo [FAIL] Build failed. See errors above.
)

pause
