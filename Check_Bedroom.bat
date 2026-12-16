@echo off
rem Builds the editor target, fixes material flags, runs the house route test, then photographs the bedroom.
setlocal
set "UE=D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
call "%~dp0Build_Editor.bat" > "%~dp0Evidence\GalleryBuild.log" 2>&1
if errorlevel 1 exit /b 1
"%UE%" "%~dp0Unreal\HSII.uproject" -run=pythonscript "-script=%~dp0Unreal\fix_nanite_usage.py" -unattended -nullrhi -nop4 "-abslog=%~dp0Evidence\NaniteFix.log" > nul 2>&1
"%UE%" "%~dp0Unreal\HSII.uproject" -unattended -nop4 -nullrhi "-ExecCmds=Automation RunTests HSII.House.Route;Quit" "-TestExit=Automation Test Queue Empty" "-abslog=%~dp0Evidence\BedroomRoute.log" > nul 2>&1
call "%~dp0Show_Bedroom.bat"
