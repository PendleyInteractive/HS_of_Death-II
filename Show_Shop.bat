@echo off
setlocal
call "%~dp0House_Environment.bat"
cd /d "%~dp0"
"%UE%\Binaries\Win64\UnrealEditor.exe" "%~dp0Unreal\HSII.uproject" -NoSplash -NoRestoreOpenAssetTabs -NoAutoSDK -nop4 "-ini:Engine:[DevOptions.Shaders]:bAllowCompilingThroughWorkers=False" "-ExecCmds=py %~dp0Unreal\show_shop.py" "-abslog=%~dp0Evidence\LiveEditor.log"
