@echo off
cd /d "%~dp0.."
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
if not exist Saved mkdir Saved
cl /nologo /std:c++20 /W4 /WX Tests\Rules.cpp /FoSaved\Rules.obj /FeSaved\Rules.exe || exit /b 1
Saved\Rules.exe || exit /b 1
echo PASS shop rule checks
