@echo off
setlocal
cd /d "%~dp0"
set "UBA_ROOT=%~dp0Unreal\Saved\UBA"
set "UE=D:\UE_5.9\Engine"
set "P=%~dp0Unreal\HSII.uproject"
call "%UE%\Build\BatchFiles\Build.bat" HSIIEditor Win64 Development -Project="%P%" -WaitMutex || exit /b 1
set "ZEN="
if exist "D:\UnrealCache\Zen\.lock" set "ZEN=-NoZenAutoLaunch=localhost:8558"
call "%UE%\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%P%" -noP4 -platform=Win64 -clientconfig=Development -build -cook %ZEN% -AdditionalCookerOptions="-ini:Engine:[DevOptions.Shaders]:bAllowCompilingThroughWorkers=False" -map=/Engine/Maps/Entry -stage -pak -iostore -archive -archivedirectory="%~dp0Unreal\Builds\CornerShopOptimized"
