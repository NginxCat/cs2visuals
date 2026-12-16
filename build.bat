@echo off
setlocal enabledelayedexpansion

:: Find MSBuild
set "MSBUILD_PATH="
for /f "usebackq tokens=*" %%i in (`"C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.Component.MSBuild -property installationPath`) do (
    set "INSTALL_DIR=%%i"
    if exist "!INSTALL_DIR!\MSBuild\Current\Bin\MSBuild.exe" (
        set "MSBUILD_PATH=!INSTALL_DIR!\MSBuild\Current\Bin\MSBuild.exe"
    )
)

if not defined MSBUILD_PATH (
    echo [!] MSBuild not found via vswhere. Trying default paths...
    if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" (
        set "MSBUILD_PATH=C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe"
    ) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Professional\MSBuild\Current\Bin\MSBuild.exe" (
        set "MSBUILD_PATH=C:\Program Files\Microsoft Visual Studio\2022\Professional\MSBuild\Current\Bin\MSBuild.exe"
    ) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\MSBuild\Current\Bin\MSBuild.exe" (
        set "MSBUILD_PATH=C:\Program Files\Microsoft Visual Studio\2022\Enterprise\MSBuild\Current\Bin\MSBuild.exe"
    )
)

if not defined MSBUILD_PATH (
    echo [!] ERROR: MSBuild.exe not found. Please ensure Visual Studio 2022 is installed.
    pause
    exit /b 1
)

echo [*] Found MSBuild: "%MSBUILD_PATH%"
echo [*] Building skyboxchanger (Release x64)...

"%MSBUILD_PATH%" skyboxchanger.sln /p:Configuration=Release /p:Platform=x64 /m

if %errorlevel% neq 0 (
    echo [!] Build FAILED.
    pause
    exit /b %errorlevel%
)

echo [+] Build SUCCESSFUL!
pause
