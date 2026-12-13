@echo off
setlocal
cd /d "%~dp0"
set "UBA_ROOT=%~dp0Unreal\Saved\UBA"
set "UE=D:\UE_5.9\Engine"
set "P=%~dp0Unreal\HSII.uproject"
call "%UE%\Build\BatchFiles\Build.bat" HSIIEditor Win64 Development -Project="%P%" -WaitMutex || exit /b 1
start "" "%UE%\Binaries\Win64\UnrealEditor.exe" "%P%"
