param([string]$Tag='Route1')
$ErrorActionPreference='Stop'
$folder=Join-Path "$PSScriptRoot\Evidence" $Tag
if(!(Test-Path "$folder\Shop.utrace")){throw "Trace missing"}
@"
TimingInsights.ExportTimerStatistics $folder\Timers.csv
TimingInsights.ExportTimingEvents $folder\Frames.csv -threads=GameThread -timers=FEngineLoop::Tick,Frame,FEngineLoop_Tick,EngineTick
"@|Set-Content "$folder\export.rsp" -Encoding ascii
$p=Start-Process "$PSScriptRoot\..\UE_5.9\Engine\Binaries\Win64\UnrealInsights.exe" -ArgumentList "-OpenTraceFile=$folder\Shop.utrace -AutoQuit -NoUI -unattended -abslog=$folder\Insights.log -ExecOnAnalysisCompleteCmd=@=$folder\export.rsp" -PassThru -WindowStyle Hidden
$p.WaitForExit()
if($p.ExitCode -or !(Test-Path "$folder\Timers.csv")){throw "Insights failed, inspect $folder\Insights.log"}
Get-Content "$folder\Frames.csv" -First 3
