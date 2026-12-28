# Export the live tour with fixed time steps, or audit all component views.
[CmdletBinding()]
param(
    [string]$EngineRoot = $env:UE_ROOT,
    [string]$FFmpeg = 'ffmpeg',
    [switch]$Proof,
    [switch]$TourCheck,
    [switch]$Cantonese,
    [switch]$Mandarin,
    [switch]$Hindi,
    [switch]$Bangla,
    [switch]$Photo,
    [switch]$Demo,
    [switch]$SkipBuild,
    [switch]$EncodeOnly,
    [switch]$FramesOnly,
    [string]$OutputDirectory,
    [int]$Warmup = 150
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
if (($EncodeOnly -or $FramesOnly) -and ($Proof -or $Photo -or $TourCheck -or $Demo -or ($EncodeOnly -and $FramesOnly))) {
    throw 'Use -EncodeOnly or -FramesOnly with a full documentary render only.'
}
if ($EncodeOnly -and !$OutputDirectory) { throw 'Pass the original render directory with -OutputDirectory.' }
if (!$EncodeOnly -and !$EngineRoot) {
    $EngineRoot = Get-ItemPropertyValue -LiteralPath 'HKCU:\Software\Epic Games\Unreal Engine\Builds' -Name '5.9' -ErrorAction SilentlyContinue
    if (!$EngineRoot) { $EngineRoot = "$env:ProgramFiles\Epic Games\UE_5.9" }
}
if (!$EncodeOnly) {
    & "$PSScriptRoot\Build.ps1" -EngineRoot $EngineRoot -SkipBuild:$SkipBuild
    $editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
}
if (!$OutputDirectory) { $OutputDirectory = Join-Path $root 'Saved' }
$OutputDirectory = [IO.Directory]::CreateDirectory($OutputDirectory).FullName
$frames = [IO.Directory]::CreateDirectory((Join-Path $OutputDirectory 'Captures')).FullName
if ($Photo) {
    $capture = Join-Path $frames 'RAV4-Studio.png'
    $started = Get-Date
    & $editor "$root\Pearl.uproject" -game -windowed -ForceRes -ResX=2560 -ResY=1440 -unattended -NoLiveCoding -nop4 -nosplash -nosound -RenderOffscreen -NoScreenMessages -dx12 -raytracing -PearlPhoto "-PearlCaptureDir=$frames" "-Warmup=$Warmup" '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' -stdout
    if ($LASTEXITCODE -or !(Test-Path -LiteralPath $capture) -or (Get-Item $capture).LastWriteTime -lt $started) { throw 'Path-traced capture failed.' }
    Write-Host "Studio photo saved at $capture"
    return
}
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
if ($Cantonese) { $mode += '-Cantonese' }
if ($Mandarin) { $mode += '-Mandarin' }
if ($Hindi) { $mode += '-Hindi' }
if ($Bangla) { $mode += '-Bangla' }
$count = if ($Proof) { 35 } elseif ($TourCheck) { 34 } elseif ($Demo) { 384 } else { 4056 }

if (!$EncodeOnly) {
    $start = Get-Date
    & $editor "$root\Pearl.uproject" -game -windowed -ResX=1920 -ResY=1080 -ForceRes -unattended -NoLiveCoding -nop4 -nosplash -nosound -RenderOffscreen -NoScreenMessages '-ExecCmds=r.ScreenPercentage 110' '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' @mode "-PearlCaptureDir=$frames" "-Warmup=$Warmup" -stdout
    if ($LASTEXITCODE) { throw "Unreal exited with code $LASTEXITCODE" }
}
for ($i=0; $i -lt $count; ++$i) {
    $file = Get-Item -LiteralPath (Join-Path $frames ('{0}{1:0000}.{2}' -f $prefix,$i,$extension))
    if ($file.Length -lt 2048 -or (!$EncodeOnly -and $file.LastWriteTime -lt $start)) { throw "Frame incomplete at $i." }
}
if ($Proof -or $TourCheck) { Write-Host "View checks saved in $frames"; return }
if ($FramesOnly) { Write-Host "$count verified frames saved in $frames"; return }
if (!(Get-Command $FFmpeg -ErrorAction SilentlyContinue)) {
    if ($EncodeOnly) { throw 'Pass -FFmpeg with an encoder path.' }
    Write-Host "$count frames saved in $frames. Pass -FFmpeg with an encoder path to produce the movie or GIF."
    return
}
if ($Demo) {
    $output = Join-Path $OutputDirectory 'Toyota-RAV4-XA50.gif'
    $graph = 'fps=12,scale=608:342:flags=lanczos,hqdn3d=1.6:1.3:3.5:2.5,mpdecimate=max=6:hi=800:lo=340:frac=0.12,split[a][b];[a]palettegen=max_colors=144:stats_mode=full[p];[b][p]paletteuse=dither=bayer:bayer_scale=5:diff_mode=rectangle'
    & $FFmpeg -hide_banner -loglevel error -y -framerate 24 -i "$frames\Demo%04d.jpg" -filter_complex $graph -fps_mode vfr -loop 0 $output
    if ($LASTEXITCODE) { throw "GIF encoding failed with code $LASTEXITCODE" }
    Write-Host "Loop saved at $output"
    return
}
$output = Join-Path $OutputDirectory 'Pearl.mp4'
# Keep the previous movie intact if encoding fails. Bound decoder, filter and
# x264 workers when rendering alongside the interactive Unreal viewer.
$partial = Join-Path $OutputDirectory 'Pearl-encoding.mp4'
# Keep this order aligned with PearlLanguages.h. Both Chinese tracks use
# Simplified Chinese captions, each synchronized to its own narration.
$tracks = @(
    @{ Stem='Tour'; Caption=''; Voice='eng'; Text='eng'; Name='English' }
    @{ Stem='Tour.zh'; Caption='.zh-Hans'; Voice='yue'; Text='zho'; Name='Cantonese' }
    @{ Stem='Tour.hi'; Caption='.hi-IN'; Voice='hin'; Text='hin'; Name='Hindi (India)' }
    @{ Stem='Tour.bn-BD'; Caption='.bn-BD'; Voice='ben'; Text='ben'; Name='Bangla (Bangladesh)' }
    @{ Stem='Tour.cmn'; Caption='.cmn-Hans'; Voice='cmn'; Text='zho'; Name='Mandarin' }
)
# Inputs 0 and 1 are the image sequence and chapters. Keep all audio streams
# before all subtitle streams for players that display streams by index.
$inputs = @()
$audioMaps = @()
$captionMaps = @()
$tags = @()
for ($i=0; $i -lt $tracks.Count; ++$i) {
    $track = $tracks[$i]
    $inputs += '-i', "$root\Content\Pearl\Data\$($track.Stem).wav", '-i', "$root\Docs\Toyota-RAV4-XA50$($track.Caption).srt"
    $audioMaps += '-map', "$($i*2+2):a:0"
    $captionMaps += '-map', "$($i*2+3):s:0"
    $cc = if ($track.Text -eq 'zho') { "Simplified Chinese ($($track.Name))" } else { $track.Name }
    $default = if ($i -eq 0) { 'default' } else { '0' }
    $tags += "-metadata:s:a:$i", "language=$($track.Voice)", "-metadata:s:a:$i", "handler_name=$($track.Name)"
    $tags += "-metadata:s:s:$i", "language=$($track.Text)", "-metadata:s:s:$i", "handler_name=$cc"
    $tags += "-disposition:a:$i", $default, "-disposition:s:$i", '0'
}
& $FFmpeg -hide_banner -loglevel error -y -threads 3 -framerate 24 -start_number 0 -i "$frames\Film%04d.jpg" -f ffmetadata -i "$root\Tools\Chapters.ffmeta" @inputs `
    -map 0:v:0 @audioMaps @captionMaps -map_chapters 1 -map_metadata 1 -c:s mov_text @tags `
    -t 169 -filter_threads 2 -vf 'fade=t=in:st=0:d=0.42,fade=t=out:st=168.42:d=0.58' -c:a aac -b:a 192k -c:v libx264 -threads:v 6 -crf 19 -maxrate 3600k -bufsize 7200k -pix_fmt yuv420p -preset fast -movflags '+faststart' $partial
if ($LASTEXITCODE) { throw "FFmpeg exited with code $LASTEXITCODE" }
Move-Item -LiteralPath $partial -Destination $output -Force
Write-Host "Movie saved at $output"
