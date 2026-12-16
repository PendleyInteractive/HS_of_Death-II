@echo off
setlocal
cd /d "%~dp0"
set "UBA_ROOT=%~dp0Unreal\Saved\UBA"
call "D:\UE_5.9\Engine\Build\BatchFiles\Build.bat" HSIIEditor Win64 Development -Project="%~dp0Unreal\HSII.uproject" -WaitMutex
