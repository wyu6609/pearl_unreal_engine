# Mechanical detail in the 2022 RAV4 Hybrid SE

![Matched cameras showing the earlier model at left and the detailed model at right](Mechanical-detail.jpg)

Top to bottom, the comparisons show a front strut stud and nut, the power-split gearset and the rear electric drive. Each row uses the same camera, crop and studio lights. The earlier captures came from the editor. The new captures came from the Windows Shipping executable.

## Inspect the changes

1. Select **Front suspension**. Orbit above the blue strut to see the threaded top studs. Look under the spring seat for the weld bead.
2. Select **Power split** and enable the cutaway. Follow the machined faces on the carrier pins, pinions and sun gear.
3. Select **Rear drive**. Rotate toward the orange cables and zoom in on the casing. The raised P-1150 mark identifies the Pearl catalog entry. The oil filter is another marked part.
4. Press **T** to see the model in motion. Hold the camera controls to inspect the assembly, then release to continue the tour.

## What changed

| Measure | Previous local build | Current source |
| --- | ---: | ---: |
| Render triangles | 1,560,915 | 3,131,339 |
| Vertices | 2,127,537 | 2,352,519 |
| Binary size, bytes | 69,791,868 | 94,036,524 |
| Ranges | 17,654 | 17,654 |
| Exported groups | 69 | 69 |
| Part descriptions | 2,034 | 2,034 |

The geometry exporter works in the original Pearl Garage frame. It converts metres to millimetres for profiling, then returns to metres for the pack. The Unreal importer converts to centimetres. Section order, names and separation vectors stay intact. Identical position and normal pairs share vertices only within a section.

- **Geometry.** The [profile pass](../Tools/DetailPack.mjs) refined 7,649 ranges. It rounds boxes and cylindrical shoulders, keeps bores open and bevels closed extrusions after checking their cap and wall topology. The suspension, steering and input hub also use denser source curves. Comparing both packs, 7,760 ranges changed triangle count.
- **Hardware.** The mesh includes 618 chamfered hex heads, 55 threaded shanks, 20 knurled wheel studs, 29 nut bores, 34 shallow tool rings, six rippled welds and 12 raised catalog marks. The knurl sits at the hub end of each wheel stud. Nine cover ranges have an estimated 0.16 mm peripheral reveal while retaining the seating plane.
- **Finish.** The [hardware material](../Tools/StudioFinishes.py) uses a cast finish at 0.46 roughness, turned metal at 0.245, plated hardware at 0.31 and brake rotors at 0.34. Cast pores, shallow depressions, machining striations and highlights on eased edges use normal, roughness and color variation. These features fade with pixel coverage. A fix to finish decoding removes dark bands caused by small interpolation errors in the cavity mask.
- **Performance.** The runtime still uses 3,569 rigid batches, 1,079 of them moving. Detailed meshes are built offline. The live procedural sections preserve per-triangle selection and independent animation. [Optional Nanite assets](Nanite.md) cover 46 mechanical groups, 9,901 ranges and 2,402,626 nondegenerate triangles. They use standard glTF metallic-roughness materials. The custom Unreal finish belongs to the viewer.

## Evidence and limits

The model is an educational reconstruction. See [dimensions and references](XA50.md) and the [baseline comparison](Realism.md). The raised P-numbers are internal identifiers. No Toyota manufacturing drawings, tooling records or inspection measurements were available for these details. Thread pitches of 1 to 1.5 mm, chamfers, clearances, welds, surface wear and the finish settings are visual estimates. The largest change in a section's axis-aligned extent relative to the previous export was about 1.23 mm at a subframe locator. That comparison measures mesh changes only.

Some compound meshes, open sheets and irregular castings retain their existing surfaces. Surface relief can soften a highlight but cannot change the silhouette. Extreme magnification can still reveal polygons. The tested Windows build does not establish a frame rate on other hardware.

## Reproduce the checks

Run from the project root after [setting up Unreal](../README.md). The binary pack is checked in. A Pearl Garage checkout is only required to regenerate it. Choose a new directory for each set of captures.

```powershell
node --test Tools/*.test.mjs
.\Tools\Build.ps1
.\Tools\Test.ps1 -SkipBuild
.\Tools\Package.ps1 -Configuration Shipping -SkipBuild -NoZip
$win = (Get-ChildItem Saved\Packages -Directory | Sort-Object Name -Descending | Select-Object -First 1).FullName + '\Shipping\Windows'
.\Tools\TestPackage.ps1 -Executable "$win\Pearl.exe" -Configuration Shipping -Camera -Lesson -Parts
$shots = (New-Item -ItemType Directory -Path "Saved\Details-$(Get-Date -Format yyyyMMdd-HHmmss)").FullName
& "$win\Pearl.exe" -windowed -ForceRes -ResX=1920 -ResY=1080 -RenderOffscreen -nosound -PearlDetailCheck "-PearlCaptureDir=$shots"
```

The local run passed 57 Node tests and 11 Unreal motion tests. The packaged viewer produced 35 view captures, eight lesson frames, eight part checks, four camera checks and five language captures. Eleven additional macro frames document the geometry. Both MP4 downloads matched the 169-second master byte for byte. The film contains 4,056 frames, five narration tracks and five subtitle tracks.
