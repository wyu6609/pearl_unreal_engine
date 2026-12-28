[CmdletBinding()]
param([string]$EngineRoot = $env:UE_ROOT, [switch]$SkipBuild, [switch]$Launch, [switch]$Documentary, [switch]$Accelerator, [switch]$Cantonese, [switch]$CityStop)
$ErrorActionPreference = 'Stop'
if (!$EngineRoot) {
    $EngineRoot = Get-ItemPropertyValue -LiteralPath 'HKCU:\Software\Epic Games\Unreal Engine\Builds' -Name '5.9' -ErrorAction SilentlyContinue
    if (!$EngineRoot) { $EngineRoot = "$env:ProgramFiles\Epic Games\UE_5.9" }
}
$root = Split-Path $PSScriptRoot -Parent
$project = Join-Path $root 'Pearl.uproject'
$editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
$assets = Join-Path $EngineRoot 'Templates\TemplateResources\Standard\ConceptCar\Content\Car\Assets'
if (!(Test-Path $editor)) { throw 'Supply -EngineRoot with the path to UE_5.9.' }
if (!(Test-Path "$assets\M_CarPaint.uasset")) { throw 'Install Templates and Feature Packs in the UE 5.9 installation options to include the Concept Car materials.' }
# Keep the original package paths for the material instance and its normal maps.
$destination = New-Item -Force -Type Directory "$root\Content\ConceptCar\Car\Assets"
foreach ($name in @('MI_CarPaint','M_CarPaint','M_Glass','M_Metal','M_TireRubber','T_CarPaintFlakes_N','T_Smudges_R')) {
    if (!(Test-Path "$destination\$name.uasset")) {
        Copy-Item -LiteralPath "$assets\$name.uasset" -Destination $destination.FullName
    }
}
if (!$SkipBuild) {
    & "$EngineRoot\Engine\Build\BatchFiles\Build.bat" PearlEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=6
    if ($LASTEXITCODE) { throw "UnrealBuildTool failed with code $LASTEXITCODE" }
}
if (!(Test-Path "$destination\M_PearlCoat.uasset") -or !(Test-Path "$destination\M_PearlGlass.uasset")) {
    $studio = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
    & $studio $project -run=pythonscript "-script=$PSScriptRoot\PearlFinish.py" -AllowCommandletRendering -RenderOffscreen -unattended -nop4 -nosplash -nosound '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False' -stdout
    if ($LASTEXITCODE -or !(Test-Path "$destination\M_PearlCoat.uasset") -or !(Test-Path "$destination\M_PearlGlass.uasset")) { throw "Concept Car finish creation failed. Check Saved\Logs\Pearl.log." }
}
if ($Launch -or $Documentary -or $Accelerator -or $CityStop) {
    $extra = if ($Documentary) { ' -Documentary' } elseif ($Accelerator) { ' -Accelerator' } elseif ($CityStop) { ' -CityStop' } else { '' }
    if ($Cantonese) { $extra += ' -Cantonese' }
    Start-Process -FilePath $editor -WorkingDirectory $root -ArgumentList ('"{0}" -game -windowed -ResX=1280 -ResY=720 -NoSplash -NoP4 -NoLiveCoding -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False{1}' -f $project,$extra)
}
