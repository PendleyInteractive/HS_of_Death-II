@echo off
setlocal
cd /d "%~dp0"
set "UBA_ROOT=%~dp0Unreal\Saved\UBA"
set "UE=D:\UE_5.9\Engine"
set "P=%~dp0Unreal\HSII.uproject"
call Unreal\Tests\Rules.bat || exit /b 1
cd /d "%~dp0"
set "UBA_ROOT=%~dp0Unreal\Saved\UBA"
call "%UE%\Build\BatchFiles\Build.bat" HSIIEditor Win64 Development -Project="%P%" -WaitMutex || exit /b 1
"%UE%\Binaries\Win64\UnrealEditor-Cmd.exe" "%P%" -unattended -nop4 -run=CompileAllBlueprints -nullrhi || exit /b 1
rem VRM4U ships sample content with one known reference error (RIG_VRoidSimple to a missing engine mesh).
rem Fail only on validation errors outside the third-party /VRM4U/ content.
set "DV=%~dp0Unreal\Saved\Logs\DataValidation.log"
"%UE%\Binaries\Win64\UnrealEditor-Cmd.exe" "%P%" -unattended -nop4 -run=DataValidation -nullrhi -abslog="%DV%"
findstr /C:"AssetCheck: Error:" "%DV%" | findstr /V /C:"/VRM4U/" | findstr /V /C:"LogInit: Display:" && (echo Project content validation errors & exit /b 1)
echo Project content validation passed
"%UE%\Binaries\Win64\UnrealEditor-Cmd.exe" "%P%" -unattended -nop4 -ExecCmds="Automation RunTests HSII;Quit" -TestExit="Automation Test Queue Empty" -ReportExportPath="%~dp0Unreal\Saved\Reports"
