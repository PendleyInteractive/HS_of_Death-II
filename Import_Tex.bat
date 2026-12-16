@echo off
setlocal
cd /d "%~dp0"
set "UBA_ROOT=%~dp0Unreal\Saved\UBA"
"D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%~dp0Unreal\HSII.uproject" -run=pythonscript -script="%~dp0Unreal\import_tex.py" -unattended -nullrhi -nop4 -abslog="%~dp0Evidence\ImportTex.log"
