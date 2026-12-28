# Nanite assets for component close-ups

The optional editor workflow builds static meshes from the same indexed geometry that the viewer reads. Use it for a dense mechanical close-up in a level or Sequencer. The live inspector still uses procedural sections to animate parts and identify the exact clicked triangle. Running these tools leaves its data and the existing packaged app untouched.

## Export the source geometry

From the project root, use Node 22 or later. Select the raw group ID in `Car.json`. Each invocation takes a new output folder with letters, digits or underscores in its name.

```powershell
node Tools/ExportNanite.mjs --id strut --out Saved/Struts01
node Tools/ExportNanite.mjs --id powerSplit --name "Planet pinion" --split --out Saved/Pinions01
node Tools/ExportNanite.mjs --mechanical --out Saved/Hardware01
node --test Tools/Nanite.test.mjs
```

The first command combines the two struts and their hardware into one rigid asset with separate materials. The second gives each pinion its own centered mesh for independent transforms. The third exports the mechanical groups in one pass, one static mesh per group. Use `--split` on an individual group for an exploded assembly. A group can contain hundreds of small ranges, so a single target name is useful for testing. Supply `--pack PATH` to read an alternate directory containing a matched `Car.json` and `Car.bin`.

## Build Unreal assets

Use the Unreal 5.9 editor installation with glTF Interchange, the Python editor plugin and Editor Scripting Utilities. Pick one of the exported manifests. This example uses the same registered engine installation as the Windows build script.

```powershell
$ue = Get-ItemPropertyValue -LiteralPath 'HKCU:\Software\Epic Games\Unreal Engine\Builds' -Name '5.9'
$project = (Resolve-Path .\Pearl.uproject).Path
$env:PEARL_NANITE = (Resolve-Path .\Saved\Struts01\assembly.json).Path
& "$ue\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project -run=pythonscript "-script=$PWD\Tools\ImportNanite.py" -AllowCommandletRendering -RenderOffscreen -unattended -nop4 -nosound -nosplash -stdout
if ($LASTEXITCODE) { throw "Nanite import failed" }
Get-Content .\Saved\Struts01\imported.json
```

The importer writes to a new folder under `/Game/PearlNanite`, outside the viewer’s always-cooked asset roots. It checks each local bounding box against the glTF source within 0.02 cm per axis, applies the mesh’s `nanite_settings` editor property, saves the asset and checks that Nanite is enabled. It writes the resulting asset paths to `imported.json`. Existing destinations are refused. If interrupted, inspect the partial assets and use a new folder name for another pass.

## Place and inspect

1. Open the reported static mesh in Unreal. Confirm the Nanite data and inspect **Nanite Visualization > Triangles** in a supported DX12 viewport.
2. For each asset, set the actor location in cm to `originCm` from `assembly.json`. Leave rotation at zero and scale at one. All meshes use the same vehicle reference frame before the viewer’s camera framing and floor adjustment.
3. For a split asset, translate it to `originCm + fraction × explodeCm` for an explosion fraction from zero to one. The importer also stores `PearlOriginCm`, `PearlSection`, `PearlName` and `PearlExplodeCm` as metadata for individual ranges. The pivot is the center of the part bounds. Mechanical joint axes and runtime drive logic must be authored separately for a Sequencer animation.

## Geometry and material limits

- Three.js source coordinates are in metres. The exporter negates X and Z, recenters each asset, and lets Interchange swap Y and Z and scale by 100. This yields the viewer’s `(-X, -Z, Y)` axes in centimetres. The same transformation applies to explosion vectors.
- The GLB contains indexed triangles, normals, a generated tangent frame and UVs, and opaque glTF metallic-roughness materials. Original section data, including unclamped color and emission, remains in the sidecar. Translucent glazing and lens covers are excluded and listed under `skipped`. A range containing both trim and glass keeps the opaque sections. Transfer specialized Pearl material effects separately if needed.
- The sidecar records source indices and offsets into each exported primitive. Nanite reorganizes triangles internally. Use split assets to preserve individual selection and motion. Original triangle indices cannot be used to pick Nanite clusters.
- The importer requests full source triangle retention, zero trim error, explicit tangents, 12-bit normals and position precision 10, corresponding to a nominal position step of 1/1024 cm. These settings describe mesh encoding. Close-up quality depends on source sampling, camera distance and Nanite's screen-space simplification.
- The high-detail fallback retains 100% of the triangles for reflections and offline shots. This costs additional editor memory and disk space. Interchange may log near-zero tangents on its initial automatic fallback before the script applies the final settings. Check the subsequent rebuild, saved asset and `imported.json` receipt. The source tests check each GLB triangle for a nonzero UV area and each vertex for a unit tangent perpendicular to its normal.
