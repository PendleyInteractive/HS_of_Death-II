@echo off
setlocal
cd /d "%~dp0"
set "UBA_ROOT=%~dp0Unreal\Saved\UBA"
"D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0Unreal\HSII.uproject" -NoSplash -NoRestoreOpenAssetTabs -NoAutoSDK -nop4 "-ini:Engine:[DevOptions.Shaders]:bAllowCompilingThroughWorkers=False" "-ExecCmds=py %~dp0Unreal\show_shop.py" "-abslog=%~dp0Evidence\LiveEditor.log"
