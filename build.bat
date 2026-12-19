@echo off
setlocal
cd /d "%~dp0"
call msvc-env.bat
if errorlevel 1 exit /b 1
lib /nologo /machine:x64 /def:vicehook\ViceHook.def /out:ViceHook.lib
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /W4 /O2 /EHsc /MT /LD /utf-8 /D_CRT_SECURE_NO_WARNINGS /I. /Ivicehook\inc TrueDeath.cpp /Fe:TrueDeath.asi /link /NOLOGO /MACHINE:X64 ViceHook.lib ole32.lib uuid.lib
exit /b %errorlevel%
