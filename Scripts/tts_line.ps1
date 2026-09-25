# Day 12 - render one voice line to a 22.05 kHz 16-bit mono WAV with the Windows System.Speech synthesizer (no cloud, no key).
# Usage (Windows PowerShell 5.1 or pwsh 7):
#   powershell -NoProfile -ExecutionPolicy Bypass -File Scripts\tts_line.ps1 -Text "..." -Out Saved\Generated\Audio\day12_vo_ranger.wav [-Voice "Microsoft David Desktop"] [-Rate -1]
param(
    [string]$Text = "Rest by the fire, traveller. Bandits hold the camp on the north bank. The pass beyond is yours once you clear it.",
    [string]$Out = "",
    [string]$Voice = "Microsoft David Desktop",
    [int]$Rate = -1
)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Speech
if ($Out -eq "") {
    $root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
    $Out = Join-Path $root "Saved\Generated\Audio\day12_vo_ranger.wav"
}
$dir = Split-Path -Parent $Out
if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Path $dir | Out-Null }
$synth = New-Object System.Speech.Synthesis.SpeechSynthesizer
$voices = $synth.GetInstalledVoices() | ForEach-Object { $_.VoiceInfo.Name }
if ($voices -contains $Voice) { $synth.SelectVoice($Voice) } else { Write-Warning "voice '$Voice' not installed; using $($synth.Voice.Name)" }
$synth.Rate = $Rate
$fmt = New-Object System.Speech.AudioFormat.SpeechAudioFormatInfo(22050, [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen, [System.Speech.AudioFormat.AudioChannel]::Mono)
$synth.SetOutputToWaveFile($Out, $fmt)
$synth.Speak($Text)
$synth.Dispose()
$bytes = (Get-Item $Out).Length
$seconds = [math]::Round(($bytes - 44) / (22050.0 * 2.0), 3)
Write-Output ("{0} voice={1} rate={2} bytes={3} duration~{4}s" -f (Split-Path -Leaf $Out), $synth.Voice.Name, $Rate, $bytes, $seconds)
