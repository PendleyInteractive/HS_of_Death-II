param([switch]$Auto4K,[string]$ExistingReport)
$ErrorActionPreference='Stop'
Set-Location -LiteralPath $PSScriptRoot
$src,$dst,$setting=if($Auto4K){'2560x1440','3840x2160','Auto'}else{'1280x720','1920x1080','DLSS'}
$out=$ExistingReport
if(!$out){
$x,$y=$dst.Split('x')
$name=$setting+'-'+(Get-Date -Format yyyyMMdd-HHmmss)
$extra=@("-Upscaler=$setting")
$exe="$pwd\Unreal\Builds\CornerShopV2\Windows\HSII.exe";
$out="$pwd\Evidence\DLSS-$name";
New-Item -ItemType Directory $out -ErrorAction Stop|Out-Null;
$argsList=@('-unattended','-RenderOffscreen','-ForceRes','-HSIICapture','-nosound','-NoSplash','-windowed',"-ResX=$x","-ResY=$y",'"-ExecCmds=Automation RunTests HSII.House.Route;Quit"','"-TestExit=Automation Test Queue Empty"',("-ReportExportPath=$out\Report"),("-abslog=$out\Game.log"))+$extra;
$proc=Start-Process -FilePath $exe -ArgumentList $argsList -WindowStyle Hidden -PassThru -Wait
if($proc.ExitCode -ne 0){throw "Game failed in $out"}
}
$report=Get-Content "$out\Report\index.json" -Raw | ConvertFrom-Json
if(!($report.tests|Where-Object {$_.fullTestPath -eq 'HSII.House.Route' -and $_.state -eq 'Success'})){throw "Route failed or missing in $out"}
$pattern="Creating\s+NGX DLSS Feature.*->$src\].*->$dst\].*NGXPerfQuality=MaxQuality"
if(!(Select-String -Path "$out\Game.log" -Pattern $pattern -Quiet)){throw "DLSS Quality not confirmed in $out"}
"Passed $setting ($src to $dst) in $out"