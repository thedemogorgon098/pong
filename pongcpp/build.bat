@echo off
:: ──────────────────────────────────────────────────────────
::  GhostPong — build script  (Windows)
::  Prerequisites: Visual Studio or MinGW, CMake, SFML
::
::  Option A — MinGW (recommended for quick setup):
::    1. Install MSYS2: https://www.msys2.org/
::    2. In MSYS2 terminal: pacman -S mingw-w64-x86_64-sfml mingw-w64-x86_64-cmake mingw-w64-x86_64-gcc
::    3. Add C:\msys64\mingw64\bin to PATH
::    4. Run this script
::
::  Option B — Visual Studio:
::    1. Download SFML: https://www.sfml-dev.org/download.php
::    2. Set SFML_DIR in the cmake command below to your SFML path
::    3. Run this script
:: ──────────────────────────────────────────────────────────

echo ═══════════════════════════════════════
echo    GhostPong Build Script (Windows)
echo ═══════════════════════════════════════
echo.

:: Detect MinGW
where g++ >nul 2>&1
if %ERRORLEVEL% == 0 (
    echo Using MinGW / g++
    cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
) else (
    echo Using Visual Studio
    :: Adjust -DSFML_DIR if needed:
    :: cmake -B build -DSFML_DIR="C:/SFML/lib/cmake/SFML"
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
)

if %ERRORLEVEL% == 0 (
    echo.
    echo ═══════════════════════════════════════
    echo    Build complete!
    echo    Run: build\ghostpong.exe
    echo ═══════════════════════════════════════
) else (
    echo.
    echo Build failed. See errors above.
)
pause
