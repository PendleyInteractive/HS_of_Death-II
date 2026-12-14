@echo off
setlocal
call "%~dp0House_Environment.bat"
cd /d "%~dp0"
"%UE%\Binaries\Win64\UnrealEditor-Cmd.exe" "%~dp0Unreal\HSII.uproject" -run=pythonscript -script="%~dp0Unreal\migrate.py" -unattended -nullrhi -nop4
