@echo off
rem Project-scoped paths. Call after setlocal so system preferences never change.
for %%I in ("%~dp0..\UE_5.9\Engine") do set "UE=%%~fI"
set "UBA_ROOT=%~dp0Unreal\Saved\UBA"
set "UE-LocalDataCachePath=%~dp0Unreal\Saved\DDC"
set "UE-ZenDataPath=%~dp0Unreal\Saved\Zen"
set "P=%~dp0Unreal\HSII.uproject"
