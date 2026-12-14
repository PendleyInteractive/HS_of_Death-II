@echo off
setlocal
call "%~dp0House_Environment.bat"
cd /d "%~dp0"
call "%UE%\Build\BatchFiles\Build.bat" HSIIEditor Win64 Development -Project="%P%" -WaitMutex -NoUBA -NoUBALocal -MaxParallelActions=4 || exit /b 1
call "%UE%\Build\BatchFiles\RunUAT.bat" BuildCookRun -UbtArgs="-NoUBA -NoUBALocal -MaxParallelActions=4" -project="%P%" -noP4 -platform=Win64 -clientconfig=Development -build -cook -AdditionalCookerOptions="-ini:Engine:[DevOptions.Shaders]:bAllowCompilingThroughWorkers=False" -map=/Engine/Maps/Entry -stage -pak -iostore -archive -archivedirectory="%~dp0Unreal\Builds\CornerShopV2"
