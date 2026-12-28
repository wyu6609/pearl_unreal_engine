# Run from the source tree against the extracted Windows executable.
# For a pre-package baseline, pass UnrealEditor.exe and -Project ...\Pearl.uproject.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Executable,
    [string]$ReportDir,
    [ValidateSet('Development','Shipping')][string]$Configuration = 'Development',
    [string]$Project,
    [switch]$SkipProof,
    [switch]$SkipLanguage,
    [switch]$Lesson,
    [switch]$Parts,
    [switch]$Camera,
    [switch]$CantoneseLesson
)
$ErrorActionPreference = 'Stop'
if ($CantoneseLesson) { $Lesson = $true }
if ($SkipProof -and $SkipLanguage -and !$Lesson -and !$Parts -and !$Camera) { throw 'Select at least one test.' }
$program = Get-Item -LiteralPath $Executable
if ($program.Extension -ne '.exe') { throw 'Supply Pearl.exe or an Unreal Editor executable.' }
$common = @('-windowed','-ForceRes','-NoSplash','-NoP4','-NoLiveCoding','-NoScreenMessages','-unattended')
if ($Project) {
    $Project = (Get-Item -LiteralPath $Project).FullName
    $common = @(('"' + $Project + '"'), '-game') + $common
    $common += '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False'
    $legacy = Join-Path (Split-Path $Project -Parent) 'Saved\Captures'
} elseif ($program.Name -like 'UnrealEditor*') {
    throw 'An editor baseline requires -Project.'
} else {
    # Check the staged manifest before driving the actual runtime. A missing
    # fallback font, for example, can leave the English view looking fine.
    $manifestPath = Join-Path $program.DirectoryName 'Manifest_UFSFiles_Win64.txt'
    $entries = @{}
    foreach ($line in (Get-Content -LiteralPath $manifestPath -Encoding UTF8)) {
        $entries[$line.Split([char]9)[0].Replace('\','/')] = $true
    }
    $required = @(
        'Engine/Content/Maps/Entry.umap',
        'Engine/Content/BasicShapes/Sphere.uasset',
        'Engine/Content/EngineFonts/Roboto.uasset',
        'Engine/Content/Slate/Fonts/DroidSansFallback.ttf',
        'Pearl/Content/ConceptCar/Car/Assets/M_PearlPhoto.uasset',
        'Pearl/Content/ConceptCar/Car/Assets/M_StudioWindow.uasset',
        'Pearl/Content/ConceptCar/Car/Assets/M_StudioGrid.uasset',
        'Pearl/Content/ConceptCar/Car/Assets/M_StudioSatin.uasset',
        'Pearl/Content/ConceptCar/Car/Assets/M_StudioTire.uasset',
        'Pearl/Content/ConceptCar/Car/Assets/M_PearlMachined.uasset',
        'Pearl/Content/Pearl/Softboxes4K.uasset',
        'Pearl/Content/Pearl/Studio.uasset',
        'Pearl/Content/Pearl/M_Hardware.uasset',
        'Pearl/Content/Pearl/M_Light.uasset',
        'Pearl/Content/Pearl/M_Lens.uasset'
    )
    foreach ($data in 'Car.bin','Car.json','Tour.srt','Tour.wav','Tour.zh.srt','Tour.zh.wav','Tour.cmn.wav','Tour.cmn.srt','Tour.hi.wav','Tour.bn-BD.wav','Tour.hi.srt','Tour.bn-BD.srt','Interface.indic.tsv','Parts-Body.indic.tsv','Parts-Drive.indic.tsv','Parts-Systems.indic.tsv','Fonts/NotoSansDevanagari-Regular.ttf','Fonts/NotoSansBengali-Regular.ttf','Fonts/NotoSansDevanagari-Bold.ttf','Fonts/NotoSansBengali-Bold.ttf','Parts-Body.tsv','Parts-Drive.tsv','Parts-Systems.tsv') {
        $required += "Pearl/Content/Pearl/Data/$data"
    }
    foreach ($asset in $required) {
        if (!$entries.ContainsKey($asset)) { throw "Missing staged asset $asset" }
    }
    foreach ($file in 'Windows.md','Engine\Extras\Redist\en-us\vc_redist.x64.exe','Pearl\Docs\Toyota-RAV4-XA50.mp4') {
        if (!(Test-Path -LiteralPath (Join-Path $program.DirectoryName $file) -PathType Leaf)) {
            throw "Missing companion file $file"
        }
    }
}
if (!$ReportDir) { $ReportDir = Join-Path (Split-Path $PSScriptRoot -Parent) 'Saved\PackageTests' }
# Give each run a new trace and capture directory. Never accept a previous run's files.
$folder = Join-Path $ReportDir ($Configuration + '-' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
$report = (New-Item -ItemType Directory -Path $folder).FullName
$captures = (New-Item -ItemType Directory -Path (Join-Path $report 'Captures')).FullName
$common += ('-PearlCaptureDir="' + $captures + '"')
$trace = Join-Path $report 'Views.utrace'
Write-Host "Pearl $Configuration checks in $report"

function Test-PearlCapture([string]$Name, [datetime]$Started) {
    $path = Join-Path $captures $Name
    # The original editor baseline predates the capture directory option.
    if ($Project -and !(Test-Path -LiteralPath $path)) {
        $source = Get-Item -LiteralPath (Join-Path $legacy $Name)
        if ($source.LastWriteTimeUtc -lt $Started) { throw "Stale editor frame $Name" }
        Copy-Item -LiteralPath $source.FullName -Destination $path
    }
    $file = Get-Item -LiteralPath $path
    $bytes = [IO.File]::ReadAllBytes($path)
    if ($file.LastWriteTimeUtc -lt $Started -or $bytes.Length -lt 2048 -or
        [BitConverter]::ToString($bytes,0,8) -ne '89-50-4E-47-0D-0A-1A-0A' -or
        [Text.Encoding]::ASCII.GetString($bytes,$bytes.Length - 8,4) -ne 'IEND') {
        throw "Missing or incomplete screenshot $path"
    }
    return $file.LastWriteTimeUtc
}

function Invoke-PearlCheck([string]$Name, [string[]]$Options, [string[]]$Frames) {
    $log = Join-Path $report "$Name.log"
    $arguments = $common + $Options + ('-abslog="' + $log + '"')
    $style = if ($Name -in 'Language','Camera') { 'Normal' } else { 'Hidden' }
    $start = [datetime]::UtcNow
    # Wait for the bootstrapper and its game process. Only the language run
    # needs a visible viewport and live audio to exercise the playback device.
    $process = Start-Process -FilePath $program.FullName -WorkingDirectory $program.DirectoryName -ArgumentList $arguments -WindowStyle $style -PassThru -Wait
    $end = [datetime]::UtcNow
    if ($process.ExitCode -ne 0) { throw "$Name exited with code $($process.ExitCode). See $report" }
    $times = foreach ($image in $Frames) { Test-PearlCapture $image $start }
    if ($Configuration -eq 'Development') {
        $text = Get-Content -LiteralPath $log -Raw -Encoding UTF8
        if ($text -notmatch 'PEARL loaded \d+ triangles' -or $text -match 'PEARL (missing|captions unavailable)|Tour audio unavailable|Fatal error') {
            throw "$Name reported a startup or asset problem. See $log"
        }
        if ($Name -eq 'Proof' -and ($text -notmatch 'PEARL finished 35 captures' -or
            (Get-Item -LiteralPath $trace).Length -lt 1024)) { throw "Missing proof result or frame trace. See $report" }
        if ($Name -eq 'Lesson' -and $text -notmatch 'PEARL city stop passed') {
            throw "Lesson checks did not complete. See $log"
        }
        if ($Name -eq 'Parts' -and $text -notmatch 'PEARL part inspection passed') {
            throw "Part inspection checks did not complete. See $log"
        }
        if ($Name -eq 'Camera' -and $text -notmatch 'PEARL tour camera passed') {
            throw "The live camera check failed. See $log"
        }
        if ($Name -eq 'Language' -and ($text -notmatch 'PEARL language switch passed' -or
            $text -notmatch 'tour mix started \(zh, frame [1-9]' -or $text -notmatch 'tour mix started \(en, frame [1-9]' -or $text -notmatch 'tour mix started \(hi-IN, frame [1-9]' -or $text -notmatch 'tour mix started \(bn-BD, frame [1-9]' -or $text -notmatch 'tour mix started \(cmn-Hans, frame [1-9]')) {
            throw "Language switch did not resume all five tracks. See $log"
        }
    }
    Write-Host "$Name passed ($($Frames.Count) screenshots)"
    [pscustomobject]@{
        Check = $Name
        ExitCode = $process.ExitCode
        Frames = $Frames.Count
        FirstCaptureSeconds = [math]::Round(($times[0] - $start).TotalSeconds,3)
        TotalSeconds = [math]::Round(($end - $start).TotalSeconds,3)
    }
}

$offscreen = @('-RenderOffscreen','-nosound','-ResX=1920','-ResY=1080','-Warmup=60')
$results = @(
    if ($Camera) {
        Invoke-PearlCheck 'Camera' @('-PearlCameraCheck','-ResX=1440','-ResY=810','-Warmup=24') (0..3 | ForEach-Object { 'Camera{0:0000}.png' -f $_ })
    }
    if (!$SkipProof) {
        $options = $offscreen + @('-PearlProof')
        if ($Configuration -eq 'Development') {
            # View0000 is assembled, View0001 exploded and View0006 hybrid.
            $options += @('-trace=cpu,frame,gpu,log,bookmark',('-tracefile="' + $trace + '"'))
        }
        Invoke-PearlCheck 'Proof' $options (0..34 | ForEach-Object { 'View{0:0000}.png' -f $_ })
    }
    if ($Lesson) {
        $options = $offscreen + '-PearlLessonCheck'
        if ($CantoneseLesson) { $options += '-Cantonese' }
        Invoke-PearlCheck 'Lesson' $options (0..7 | ForEach-Object { 'Lesson{0:0000}.png' -f $_ })
    }
    if ($Parts) {
        Invoke-PearlCheck 'Parts' @('-RenderOffscreen','-nosound','-ResX=1280','-ResY=720','-Warmup=40','-PearlPickCheck') (0..7 | ForEach-Object { 'Part{0:0000}.png' -f $_ })
        $master = (Get-FileHash -LiteralPath (Join-Path $PSScriptRoot '..\Docs\Toyota-RAV4-XA50.mp4')).Hash
        foreach ($filename in 'Toyota-RAV4-XA50.mp4','Toyota-RAV4-XA50 (1).mp4') {
            if ((Get-FileHash -LiteralPath (Join-Path $captures $filename)).Hash -ne $master) {
                throw "The exported documentary differs from the master. See $captures"
            }
        }
    }
    if (!$SkipLanguage) {
        Invoke-PearlCheck 'Language' @('-PearlLanguageCheck','-ResX=1440','-ResY=810') @('LiveZH.png','LiveEN.png','LiveHI.png','LiveBN.png','LiveCMN.png')
    }
)
[pscustomobject]@{
    Configuration = $Configuration
    Executable = $program.Name
    Version = $program.VersionInfo.FileVersion
    PowerShell = $PSVersionTable.PSVersion.ToString()
    Windows = [Environment]::OSVersion.VersionString
    EditorBaseline = [bool]$Project
    ChineseLesson = [bool]$CantoneseLesson
    Results = $results
} | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $report 'summary.json') -Encoding UTF8
Write-Host "Review $captures for materials, Chinese text and the direction of power flow."
