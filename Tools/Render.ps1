# Export the live tour with fixed time steps, or audit all component views.
[CmdletBinding()]
param(
    [string]$EngineRoot = $env:UE_ROOT,
    [string]$FFmpeg = 'ffmpeg',
    [switch]$Proof,
    [switch]$TourCheck,
    [switch]$Demo,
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
$mode = @($(if ($Proof) { '-PearlProof' } else { '-PearlFilm' }))
$prefix = if ($Proof) { 'View' } else { 'Film' }
$extension = if ($Proof) { 'png' } else { 'jpg' }
if ($TourCheck) {
    if ($Proof) { throw 'Select one validation mode.' }
    $mode = @('-PearlFilm','-TourCheck')
    $prefix = 'Check'
}
if ($Demo) {
    if ($Proof -or $TourCheck) { throw 'Select a single render mode.' }
    $mode = @('-PearlFilm','-PearlDemo')
    $prefix = 'Demo'
}
$count = if ($Proof) { 25 } elseif ($TourCheck) { 26 } elseif ($Demo) { 384 } else { 3576 }
$frames = Join-Path $root 'Saved\Captures'
$start = Get-Date
& $editor "$root\Pearl.uproject" -game -windowed -ResX=1920 -ResY=1080 -ForceRes -unattended -NoLiveCoding -nop4 -nosplash -nosound -RenderOffscreen -NoScreenMessages '-ExecCmds=r.ScreenPercentage 110' '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' @mode "-Warmup=$Warmup" -stdout
if ($LASTEXITCODE) { throw "Unreal exited with code $LASTEXITCODE" }
for ($i=0; $i -lt $count; ++$i) {
    $file = Get-Item -LiteralPath (Join-Path $frames ('{0}{1:0000}.{2}' -f $prefix,$i,$extension))
    if ($file.Length -lt 2048 -or $file.LastWriteTime -lt $start) { throw "Frame incomplete at $i." }
}
if ($Proof -or $TourCheck) { Write-Host "View checks saved in $frames"; return }
if (!(Get-Command $FFmpeg -ErrorAction SilentlyContinue)) {
    Write-Host "$count frames saved in $frames. Pass -FFmpeg with an encoder path to produce the movie or GIF."
    return
}
if ($Demo) {
    $output = Join-Path $root 'Saved\Toyota-RAV4-XA50.gif'
    $graph = 'fps=12,scale=608:342:flags=lanczos,hqdn3d=1.6:1.3:3.5:2.5,mpdecimate=max=6:hi=800:lo=340:frac=0.12,split[a][b];[a]palettegen=max_colors=144:stats_mode=full[p];[b][p]paletteuse=dither=bayer:bayer_scale=5:diff_mode=rectangle'
    & $FFmpeg -hide_banner -loglevel error -y -framerate 24 -i "$frames\Demo%04d.jpg" -filter_complex $graph -fps_mode vfr -loop 0 $output
    if ($LASTEXITCODE) { throw "GIF encoding failed with code $LASTEXITCODE" }
    Write-Host "Loop saved at $output"
    return
}
$output = Join-Path $root 'Saved\Pearl.mp4'
& $FFmpeg -hide_banner -loglevel error -y -framerate 24 -start_number 0 -i "$frames\Film%04d.jpg" -i "$root\Content\Pearl\Data\Tour.wav" -i "$root\Docs\Toyota-RAV4-XA50.srt" -f ffmetadata -i "$root\Tools\Chapters.ffmeta" -map 0:v:0 -map 1:a:0 -map 2:s:0 -map_chapters 3 -map_metadata 3 -c:s mov_text -metadata:s:s:0 language=eng -disposition:s:0 0 -t 149 -vf 'fade=t=in:st=0:d=0.42,fade=t=out:st=148.42:d=0.58' -c:a aac -b:a 256k -c:v libx264 -crf 19 -maxrate 4850k -bufsize 9700k -pix_fmt yuv420p -preset medium -movflags '+faststart' $output
if ($LASTEXITCODE) { throw "FFmpeg exited with code $LASTEXITCODE" }
Write-Host "Movie saved at $output"
