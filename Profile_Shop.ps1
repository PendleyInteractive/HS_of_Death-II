param([string]$Build='CornerShopV2',[string]$Series='Replay',[int[]]$Heights=@(1080,1440,2160),[ValidateRange(50,100)][int]$ScreenPercentage=100,[string]$Tests='HSII',[int]$TimeoutSeconds=240,[string]$Exec='',[string]$GameArgs='')
$ErrorActionPreference='Stop'
$base=Join-Path $PSScriptRoot "Unreal\Builds\$Build\Windows\HSII"
$exe=Join-Path $base 'Binaries\Win64\HSII.exe'
foreach($h in $Heights){
 $w=[int]($h*16/9)
 $tag="$Series$h"
 $out="$PSScriptRoot\Evidence\$tag"
 if(Test-Path $out){throw "Keep existing results. Choose a different series."}
 New-Item -ItemType Directory $out|Out-Null
 $argsList="-unattended -RenderOffscreen -ForceRes -NoSplash -windowed -ResX=$w -ResY=$h -NoVSync -nosound -NoSteam $GameArgs -abslog=$out\Game.log -ReportExportPath=$out\Report -trace=cpu,frame,gpu,loadtime -tracefile=$out\Shop.utrace `"-ExecCmds=r.ScreenPercentage $ScreenPercentage,$Exec,Shot,Automation RunTests $Tests;Quit`" `"-TestExit=Automation Test Queue Empty`""
 $clock=[Diagnostics.Stopwatch]::StartNew()
 $stamp=Get-Date
 $proc=Start-Process -FilePath $exe -ArgumentList $argsList -WindowStyle Hidden -PassThru
 $prev=0.0;$last=0.0
 while(!$proc.WaitForExit(950)){
  $proc.Refresh()
  $elapsed=$clock.Elapsed.TotalSeconds
  $now=$proc.TotalProcessorTime.TotalSeconds
  $gpu=(& nvidia-smi --query-gpu=utilization.gpu,memory.used --format=csv,noheader,nounits|Select-Object -First 1) -split ','
  [pscustomobject]@{Seconds=[math]::Round($elapsed,2);ProcessCpuPct=[math]::Round(100*($now-$prev)/($elapsed-$last)/[Environment]::ProcessorCount,2);WorkingMiB=[math]::Round($proc.WorkingSet64/1MB,1);GpuPct=$gpu[0];TotalVRAMMiB=$gpu[1].Trim()}|Export-Csv "$out\samples.csv" -NoTypeInformation -Append
  $prev=$now;$last=$elapsed
  if($elapsed -gt $TimeoutSeconds){throw 'Test timeout. Inspect process before retrying.'}
 }
 "Exit $($proc.ExitCode) after $($clock.Elapsed.TotalSeconds) seconds"|Tee-Object "$out\status.txt"
 Get-ChildItem "$base\Saved\Screenshots" -File -Recurse -Filter *.png|Where-Object LastWriteTime -ge $stamp|Copy-Item -Destination $out
 if($proc.ExitCode -or !(Select-String -Path "$out\Game.log" -SimpleMatch -Pattern 'Result={Success} Name={Route}' -Quiet)){throw "Route failure $tag"}
 & "$PSScriptRoot\Export_Trace.ps1" -Tag $tag
}
