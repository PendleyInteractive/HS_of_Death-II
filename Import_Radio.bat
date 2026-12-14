@echo off
setlocal
call "%~dp0House_Environment.bat"
cd /d "%~dp0"
call "%UE%\Build\BatchFiles\Build.bat" HSIIEditor Win64 Development -Project="%P%" -WaitMutex -NoUBA -NoUBALocal -MaxParallelActions=4 || exit /b 1
if not exist Unreal\Content\Env\Props\SM_ValveRadio.uasset "%UE%\Binaries\Win64\UnrealEditor-Cmd.exe" "%P%" -run=pythonscript -script="%~dp0Unreal\import_radio.py" -unattended -nullrhi -nop4 || exit /b 1
if not exist Unreal\Content\Env\Props\SM_ValveRadio.uasset exit /b 1
