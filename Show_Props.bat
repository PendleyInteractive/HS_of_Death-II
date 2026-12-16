@echo off
setlocal
cd /d "%~dp0"
set "UBA_ROOT=%~dp0Unreal\Saved\UBA"
"D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0Unreal\HSII.uproject" -NoSplash -NoRestoreOpenAssetTabs -NoAutoSDK -nop4 "-ExecCmds=py %~dp0Unreal\show_props_pie.py" "-abslog=%~dp0Evidence\PropShowcase.log"
