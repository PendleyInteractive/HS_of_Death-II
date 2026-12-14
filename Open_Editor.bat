@echo off
setlocal
call "%~dp0House_Environment.bat"
cd /d "%~dp0"
call "%UE%\Build\BatchFiles\Build.bat" HSIIEditor Win64 Development -Project="%P%" -WaitMutex -NoUBA -NoUBALocal -MaxParallelActions=4 || exit /b 1
start "" "%UE%\Binaries\Win64\UnrealEditor.exe" "%P%" "-ini:Engine:[DevOptions.Shaders]:bAllowCompilingThroughWorkers=False"
