param([string]$Series='Replay')
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$rows=foreach($h in 1080,1440,2160){
 $out="$PSScriptRoot\Evidence\$Series$h"
 if(!(Test-Path "$out\Frames.csv")){continue}
 $test=(Get-Content "$out\Report\index.json" -Raw|ConvertFrom-Json).tests|Where-Object testDisplayName -eq 'Route'
 $png=Get-ChildItem $out -Filter '*.png'|Sort-Object Name|Select-Object -Last 1
 $img=[Drawing.Image]::FromFile($png.FullName)
 $size="$($img.Width)x$($img.Height)"
 $img.Dispose()
 $ticks=@(Import-Csv "$out\Frames.csv"|Where-Object {$_.Depth -eq '0'}|ForEach-Object {[double]$_.StartTime})
 $length=[double]$test.duration
 $t0=$ticks[-1]-$length
 $intervals=@(for($i=1;$i -lt $ticks.Count;$i++){if($ticks[$i-1] -ge $t0){1000*($ticks[$i]-$ticks[$i-1])}})|Sort-Object
 $n=$intervals.Count
 if($n -lt 2){throw "Not enough samples at $size"}
 $mean=($intervals|Measure-Object -Average).Average
 $samples=Import-Csv "$out\samples.csv"
 $samples=$samples|Where-Object {[double]$_.Seconds -gt [double]$samples[-1].Seconds-$length}
 $load=(Select-String -Path "$out\Game.log" -Pattern 'Took ([0-9.]+) seconds to LoadMap'|Select-Object -First 1).Matches[0].Groups[1].Value
 [pscustomobject]@{
 Size=$size;Result=$test.state;Intervals=$n;FPS=[math]::Round(1000/$mean,1);MeanMs=[math]::Round($mean,2);
 P95Ms=[math]::Round($intervals[[math]::Ceiling(.95*$n)-1],2);P99Ms=[math]::Round($intervals[[math]::Ceiling(.99*$n)-1],2);
 MaxMs=[math]::Round($intervals[-1],2);Over50ms=@($intervals|Where-Object {$_ -gt 50}).Count;
 CPU=[math]::Round(($samples|Measure-Object ProcessCpuPct -Average).Average,1);
 GPU=[math]::Round(($samples|Measure-Object GpuPct -Average).Average,1);
 PeakRAMMiB=($samples|Measure-Object WorkingMiB -Maximum).Maximum;
 PeakVRAMMiB=($samples|Measure-Object TotalVRAMMiB -Maximum).Maximum;
 MapLoadSeconds=$load
 }
}
$rows|Export-Csv "$PSScriptRoot\Evidence\$Series-summary.csv" -NoTypeInformation
Get-Content "$PSScriptRoot\Evidence\$Series-summary.csv"
