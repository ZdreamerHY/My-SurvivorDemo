@echo off
setlocal enabledelayedexpansion

REM ============================================================
REM  SurvivorDemo one-click packaging script
REM  Double-click to build Release, bundle DLLs, and zip a share pack.
REM ============================================================

set "PROJECT_DIR=D:\SurvivorDemo"
set "BUILD_DIR=%PROJECT_DIR%\build-rel"
set "MINGW_BIN=C:\TDM-GCC-64\bin"
set "VCPKG_TOOLCHAIN=D:\vcpkg\scripts\buildsystems\vcpkg.cmake"
set "DIST_DIR=%PROJECT_DIR%\dist"
set "STAGE=%DIST_DIR%\SurvivorDemo"
set "OUT_ZIP=%DIST_DIR%\SurvivorDemo.zip"

REM ---- 0. Pre-flight checks ----
where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] cmake not found in PATH.
    pause & exit /b 1
)

if not exist "%MINGW_BIN%\" (
    echo [ERROR] MinGW bin dir not found: %MINGW_BIN%
    echo         Fix MINGW_BIN at the top of this script to your compiler bin dir.
    pause & exit /b 1
)

if not exist "%VCPKG_TOOLCHAIN%" (
    echo [ERROR] vcpkg toolchain not found: %VCPKG_TOOLCHAIN%
    echo         Fix VCPKG_TOOLCHAIN at the top of this script.
    pause & exit /b 1
)

REM ---- 1. Configure + Build (Release) ----
echo [1/4] Configuring and building Release...
if not exist "%BUILD_DIR%\CMakeCache.txt" (
    cmake -S "%PROJECT_DIR%" -B "%BUILD_DIR%" -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN%
) else (
    cmake -S "%PROJECT_DIR%" -B "%BUILD_DIR%" -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=%VCPKG_TOOLCHAIN%
)
if errorlevel 1 (
    echo [ERROR] CMake configure failed. Removing build-rel so the next run reconfigures cleanly.
    rmdir /S /Q "%BUILD_DIR%"
    pause & exit /b 1
)
cmake --build "%BUILD_DIR%" --config Release
if errorlevel 1 (
    echo [ERROR] Build failed.
    pause & exit /b 1
)

REM ---- 2. Copy MinGW runtime DLLs only if present ----
REM NOTE: TDM-GCC-64 links libgcc/libstdc++/winpthread STATICALLY by default,
REM so build\bin normally has none of them and the exe still runs fine on a
REM clean machine. We copy only the ones that exist, as insurance for the
REM case you switch to a dynamic-linking toolchain. (libgcc has no DLL here.)
echo [2/4] Copying MinGW runtime libraries (if any)...
for %%F in (libstdc++-6.dll libwinpthread-1.dll) do (
    if exist "%MINGW_BIN%\%%F" copy /Y "%MINGW_BIN%\%%F" "%BUILD_DIR%\bin\" >nul
)

REM ---- 3. Sanity check: SFML DLLs present? ----
if not exist "%BUILD_DIR%\bin\sfml-system-3.dll" (
    echo [ERROR] sfml-system-3.dll missing in build-rel\bin.
    echo         vcpkg did not copy SFML DLLs. Check your vcpkg/CMake setup.
    pause & exit /b 1
)

REM ---- 4. Stage + Package into zip ----
echo [3/4] Staging and packaging into zip...
if exist "%STAGE%" rmdir /S /Q "%STAGE%"
mkdir "%STAGE%"
xcopy /E /I /Y "%BUILD_DIR%\bin\*" "%STAGE%" >nul
powershell -NoProfile -Command "Compress-Archive -Path '%STAGE%' -DestinationPath '%OUT_ZIP%' -Force"
if errorlevel 1 (
    echo [ERROR] Packaging failed.
    pause & exit /b 1
)

echo [4/4] Done! Share package created:
echo   %OUT_ZIP%
echo Your friend extracts it and double-clicks SurvivorDemo.exe. No install needed.
pause
