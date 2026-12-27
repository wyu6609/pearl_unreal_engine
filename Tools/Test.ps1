# Validate the mechanical relationships in the same module that drives the viewer.
[CmdletBinding()]
param([string]$EngineRoot = $env:UE_ROOT, [switch]$SkipBuild)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
if (!$EngineRoot) {
    $EngineRoot = Get-ItemPropertyValue -LiteralPath 'HKCU:\Software\Epic Games\Unreal Engine\Builds' -Name '5.9' -ErrorAction SilentlyContinue
    if (!$EngineRoot) { $EngineRoot = "$env:ProgramFiles\Epic Games\UE_5.9" }
}
& "$PSScriptRoot\Build.ps1" -EngineRoot $EngineRoot -SkipBuild:$SkipBuild
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$report = Join-Path $root 'Saved\MotionReport'
$start = Get-Date
& $editor "$root\Pearl.uproject" -unattended -NullRHI -nosound -nop4 -nosplash -NoLiveCoding -NoScreenMessages '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' '-ExecCmds=Automation RunTests Pearl.Motion' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$report" -stdout -FullStdOutLogOutput -NoLogTimes
if ($LASTEXITCODE) { throw "Unreal automation failed with code $LASTEXITCODE." }
$file = Get-Item -LiteralPath "$report\index.json"
$result = Get-Content -LiteralPath $file.FullName -Raw -Encoding UTF8 | ConvertFrom-Json
if ($file.LastWriteTime -lt $start -or $result.failed -or $result.succeeded -lt 3) {
    throw "Incomplete or failing suite. Check $report\index.json."
}
Write-Host "$($result.succeeded) Pearl motion tests passed."
