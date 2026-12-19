@echo off
rem Shared environment setup. Call from build.bat/test.bat; keeps changes in the caller.
where cl >nul 2>&1
if not errorlevel 1 (
    if /i "%VSCMD_ARG_TGT_ARCH%"=="x86" (
        echo Run this from an x64 Native Tools prompt, not an x86 prompt.
        exit /b 1
    )
    exit /b 0
)
set "TRUEDEATH_VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "TRUEDEATH_VSROOT="
if not exist "%TRUEDEATH_VSWHERE%" (
    echo Visual Studio C++ tools not found. Install Desktop development with C++.
    exit /b 1
)
setlocal EnableDelayedExpansion
for /f "usebackq delims=" %%I in (`""!TRUEDEATH_VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath"`) do set "TRUEDEATH_VSROOT=%%I"
endlocal & set "TRUEDEATH_VSROOT=%TRUEDEATH_VSROOT%"
if not defined TRUEDEATH_VSROOT (
    echo Visual Studio C++ tools not found. Install Desktop development with C++.
    exit /b 1
)
call "%TRUEDEATH_VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
where cl >nul 2>&1
exit /b %errorlevel%
