@echo off
setlocal
call "%~dp0House_Environment.bat"
cd /d "%~dp0"
call Unreal\Tests\Rules.bat || exit /b 1
cd /d "%~dp0"
call "%UE%\Build\BatchFiles\Build.bat" HSIIEditor Win64 Development -Project="%P%" -WaitMutex -NoUBA -NoUBALocal -MaxParallelActions=4 || exit /b 1
"%UE%\Binaries\Win64\UnrealEditor-Cmd.exe" "%P%" -unattended -nop4 -run=CompileAllBlueprints -nullrhi || exit /b 1
rem VRM4U ships sample content with one known reference error (RIG_VRoidSimple to a missing engine mesh).
rem Fail only on validation errors outside the third-party /VRM4U/ content.
set "DV=%~dp0Unreal\Saved\Logs\DataValidation.log"
"%UE%\Binaries\Win64\UnrealEditor-Cmd.exe" "%P%" -unattended -nop4 -run=DataValidation -nullrhi -abslog="%DV%"
findstr /C:"AssetCheck: Error:" "%DV%" | findstr /V /C:"/VRM4U/" | findstr /V /C:"LogInit: Display:" && (echo Project content validation errors & exit /b 1)
echo Project content validation passed
"%UE%\Binaries\Win64\UnrealEditor-Cmd.exe" "%P%" "-ini:Engine:[DevOptions.Shaders]:bAllowCompilingThroughWorkers=False" -unattended -nop4 -ExecCmds="Automation RunTests HSII;Quit" -TestExit="Automation Test Queue Empty" -ReportExportPath="%~dp0Unreal\Saved\Reports"
