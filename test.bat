@echo off
setlocal
cd /d "%~dp0"
call msvc-env.bat
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /W4 /EHsc /MT test.cpp /Fe:test.exe /link /MACHINE:X64 ole32.lib uuid.lib
if errorlevel 1 exit /b 1
test.exe
exit /b %errorlevel%
