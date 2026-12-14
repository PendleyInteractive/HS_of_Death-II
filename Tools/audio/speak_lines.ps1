# Render each whisper line with the offline Windows speech voices into dry WAVs.
# make_sounds.py then turns them into whispers. Run: powershell -File Tools/audio/speak_lines.ps1 <out_dir>
param([string]$Out = (Join-Path $PSScriptRoot '..\..\Unreal\Saved\Sounds2\voice'))
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Speech
New-Item -ItemType Directory -Force -Path $Out | Out-Null
$lines = Get-Content -Raw (Join-Path $PSScriptRoot 'whisper_lines.json') | ConvertFrom-Json
$voices = @('Microsoft David Desktop', 'Microsoft Zira Desktop')
$format = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(22050, [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen, [System.Speech.AudioFormat.AudioChannel]::Mono)
foreach ($mood in $lines.PSObject.Properties.Name) {
    if ($mood -like '_*') { continue }
    $i = 0
    foreach ($text in $lines.$mood) {
        $s = New-Object System.Speech.Synthesis.SpeechSynthesizer
        # Alternate voices so the thing never settles into one person.
        $s.SelectVoice($voices[$i % 2]); $s.Rate = -3
        $path = Join-Path $Out ("w_{0}_{1}.wav" -f $mood, $i)
        $s.SetOutputToWaveFile($path, $format); $s.Speak($text); $s.Dispose()
        Write-Output "HSII voice $path"
        $i++
    }
}
