# Export the live tour with fixed time steps, or audit all component views.
[CmdletBinding()]
param(
    [string]$EngineRoot = $env:UE_ROOT,
    [string]$FFmpeg = 'ffmpeg',
    [switch]$Proof,
    [switch]$SkipBuild,
    [int]$Warmup = 150
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
if (!$EngineRoot) {
    $EngineRoot = Get-ItemPropertyValue -LiteralPath 'HKCU:\Software\Epic Games\Unreal Engine\Builds' -Name '5.9' -ErrorAction SilentlyContinue
    if (!$EngineRoot) { $EngineRoot = "$env:ProgramFiles\Epic Games\UE_5.9" }
}
& "$PSScriptRoot\Build.ps1" -EngineRoot $EngineRoot -SkipBuild:$SkipBuild
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$mode = if ($Proof) { '-PearlProof' } else { '-PearlFilm' }
$prefix = if ($Proof) { 'View' } else { 'Tour' }
$count = if ($Proof) { 15 } else { 1080 }
$frames = Join-Path $root 'Saved\Captures'
$start = Get-Date
& $editor "$root\Pearl.uproject" -game -windowed -ResX=1920 -ResY=1080 -ForceRes -unattended -NoLiveCoding -nop4 -nosplash -nosound -RenderOffscreen -NoScreenMessages '-ExecCmds=r.ScreenPercentage 125' '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' $mode "-Warmup=$Warmup" -stdout
if ($LASTEXITCODE) { throw "Unreal exited with code $LASTEXITCODE" }
for ($i=0; $i -lt $count; ++$i) {
    $file = Get-Item -LiteralPath (Join-Path $frames ('{0}{1:0000}.png' -f $prefix,$i))
    if ($file.Length -lt 2048 -or $file.LastWriteTime -lt $start) { throw "Frame incomplete at $i." }
}
if ($Proof) { Write-Host "View checks saved in $frames"; return }
if (!(Get-Command $FFmpeg -ErrorAction SilentlyContinue)) {
    Write-Host "1080 frames saved in $frames. Pass -FFmpeg with an encoder path to also produce an MP4."
    return
}
$output = Join-Path $root 'Saved\Pearl.mp4'
& $FFmpeg -hide_banner -loglevel warning -y -framerate 30 -start_number 0 -i "$frames\Tour%04d.png" -frames:v $count -an -c:v libx264 -crf 16 -pix_fmt yuv420p -preset medium -movflags '+faststart' $output
if ($LASTEXITCODE) { throw "FFmpeg exited with code $LASTEXITCODE" }
Write-Host "Movie saved at $output"
