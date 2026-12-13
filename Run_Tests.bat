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
for %%T in (CompileAllBlueprints DataValidation) do (
 "%UE%\Binaries\Win64\UnrealEditor-Cmd.exe" "%P%" -unattended -nop4 -run=%%T -nullrhi || exit /b 1
)
"%UE%\Binaries\Win64\UnrealEditor-Cmd.exe" "%P%" -unattended -nop4 -ExecCmds="Automation RunTests HSII;Quit" -TestExit="Automation Test Queue Empty" -ReportExportPath="%~dp0Unreal\Saved\Reports"
