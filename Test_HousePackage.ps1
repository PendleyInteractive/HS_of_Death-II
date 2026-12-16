# Run from the project root after Build_Game.bat. Keep raw evidence out of Git.
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$windows = Join-Path $PSScriptRoot 'Unreal\Builds\CornerShopV2\Windows'
$exe = Join-Path $windows 'HSII.exe'
if (!(Test-Path -LiteralPath $exe)) { throw 'Missing packaged launcher' }
$start = Get-Date
$out = Join-Path $PSScriptRoot ('Evidence\HouseSurvey-' + $start.ToString('yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Path $out | Out-Null
$arguments = @('-unattended','-RenderOffscreen','-ForceRes','-HSIICapture','-HSIIRooms','-nosound','-NoSplash','-windowed',
 '-ResX=1920','-ResY=1080','"-ExecCmds=Automation RunTests HSII;Quit"','"-TestExit=Automation Test Queue Empty"',
 ('"-ReportExportPath=' + $out + '\Report"'), ('"-abslog=' + $out + '\Game.log"'))
$process = Start-Process -FilePath $exe -ArgumentList $arguments -PassThru -Wait -WindowStyle Hidden
$shots = @(Get-ChildItem -LiteralPath "$windows\HSII\Saved\Screenshots\Windows" -Filter '*.png' |
 Where-Object LastWriteTime -ge $start | Sort-Object LastWriteTime)
$shots | Copy-Item -Destination $out
Write-Output "$out recorded $($shots.Count) screenshots"
$report = Get-Content -Raw -LiteralPath "$out\Report\index.json" | ConvertFrom-Json
$report.tests | Select-Object fullTestPath,state,duration
foreach ($test in 'HSII.House.Route','HSII.Shop.Route') {
 if (!($report.tests | Where-Object { $_.fullTestPath -eq $test -and $_.state -eq 'Success' })) { throw "$test missing or failed" }
}
if ($process.ExitCode -ne 0 -or $shots.Count -lt 29) { throw 'Incomplete packaged survey' }
