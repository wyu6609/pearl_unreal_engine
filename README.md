# Toyota RAV4 5th Gen Hybrid

Explore the **2022 RAV4 Hybrid SE AWD (XA50)** in Unreal Engine 5.9. The Pearl Garage preset opens fully assembled. Pull the body apart, reveal the running chassis and follow the path from the front motor back to the battery.

**[▶ Watch the full documentary on Google Drive](https://drive.google.com/file/d/1AibS68XgNEFocaxUq6F9ICtFxZce2eHf/view?usp=sharing)** · 2 min 29 s · 1080p · Narrated in English

[![Watch the documentary. The RAV4 body and hybrid drivetrain separate and reassemble in this animated preview.](Docs/Toyota-RAV4-XA50.gif)](https://drive.google.com/file/d/1AibS68XgNEFocaxUq6F9ICtFxZce2eHf/view?usp=sharing)

[Open the GIF](Docs/Toyota-RAV4-XA50.gif) | [MP4 file on GitHub](Docs/Toyota-RAV4-XA50.mp4) | [English subtitles](Docs/Toyota-RAV4-XA50.srt) | [XA50 measurements and sources](Docs/XA50.md) | [Hybrid system](Docs/Hybrid.md)

## Launch on Windows

Double-click **Preview.cmd**. The launcher builds PearlEditor, copies the installed Concept Car materials into an ignored project folder, prepares pearl paint and tinted glazing, then opens the app. The first run compiles shaders. Use **Play documentary** or **T** for the narrated tour. To start directly in the tour, use `Preview.cmd -Documentary`.

- Install Unreal Engine 5.9 with **Templates and Feature Packs**, DX12 and Shader Model 6 support. The development build used MSVC 14.44, Windows SDK 10.0.26100 and UE 5.9.0.
- The Windows viewer reads the checked-in geometry, studio environment and audio locally. It needs no Node installation or web server.
- In Unreal Editor, use **Play** from Entry after setup. The studio is created at runtime. **Pearl.uproject** preserves the original module and asset paths.
- For a custom engine location, run `.\Tools\Build.ps1 -EngineRoot 'D:\Epic\UE_5.9' -Launch` in PowerShell.

## Inspect the car

All **20 views** open at **0% separation**, fully assembled with covers in place. Drag the bottom slider to separate the parts. Selecting the same view again resets the camera and assembly.

| Control | Action |
| --- | --- |
| Drag / mouse wheel | Orbit / zoom |
| Arrow keys | Previous or next view |
| A / E | Assemble / explode |
| C | Toggle the cutaway in supported views |
| Space | Pause or resume animation and narration |
| O / R | Toggle auto orbit / reset the view |
| T / H | Play or stop the documentary / hide or show controls |
| Esc | Exit the standalone viewer |

| Select | Look for |
| --- | --- |
| [Full vehicle](Docs/Original.jpg) | Press **E** for the [exploded view](Docs/Exploded.jpg). Press **A**, then **C** for the [running chassis](Docs/Cutaway.jpg). |
| [Engine](Docs/Engine.jpg) | Press **C** to see the crankshaft, connecting rods, pistons, camshafts and timing chain. [Cooling and manifold notes](Docs/EngineDetails.md) |
| [Hybrid system](Docs/Hybrid.jpg) | Cyan pulses show drive power. Open [Energy recovery](Docs/Recovery.jpg) for green pulses returning to the pack. The pulses fade as the harness separates. |
| [Front suspension](Docs/Front-suspension.jpg) and [rear suspension](Docs/Rear-suspension.jpg) | Compare a spring around a front strut with a separate rear shock and coil. [Mounting details](Docs/Suspension.md) |
| [Steering](Docs/Steering.jpg) | Follow the handwheel, shafts and tie rods. **C** uncovers the [rack and electric assist](Docs/Steering-internals.jpg). |
| [Brake controls](Docs/Brake-controls.jpg) | Follow the pedal to the master cylinder and [actuator](Docs/Actuator.jpg). In **Wheels & brakes**, press **C** to inspect the left front disc, caliper and pads. |
| [Cabin & cargo](Docs/Cabin.jpg) | Inspect the seats, dashboard, rear trim and spare wheel storage. |

## Documentary

[Watch on Google Drive](https://drive.google.com/file/d/1AibS68XgNEFocaxUq6F9ICtFxZce2eHf/view?usp=sharing), [preview the first 11 seconds](Docs/Pearl.webp) or press **T** in the Unreal viewer. The film pairs live cutaways with narration, mechanical sound effects and an original score. The MP4 includes eight chapters and selectable English captions. Chapter markers depend on player support.

| Start | Chapter | Start | Chapter |
| --- | --- | --- | --- |
| 0:00 | Engine and crankshaft | 1:17 | Front struts and rear shocks |
| 0:18 | Power split and eCVT | 1:35 | Electric power steering |
| 0:38 | Battery, inverter and MG2 | 1:52 | Hydraulic brake controls |
| 0:57 | Electric all-wheel drive | 2:10 | Regenerative braking |

## What the model reproduces

- **Geometry.** The [Pearl Garage source](https://github.com/wyu6609/pearl-garage/blob/9082d7e3a9ee66c4d6d35e8b98d2ea5654bc35f9/src/model/exploded.js) supplies Original Pearl. The exporter omits the optional black roof spoiler, retains the factory roof cap and adds suspension, cooling, steering and brake detail. Its 64 groups contain 1,388,293 triangles. The binary stores vertices and indices. The manifest preserves part names and separation vectors.
- **Motion.** [PearlMotion.cpp](Source/Pearl/PearlMotion.cpp) uses slider-crank geometry, valve timing, a circulating timing chain, planetary speed relationships and front and rear reductions. The steering linkage and brake pedal use explicit pivot points. The shell separates by prescribed translations.
- **Rendering.** [PearlFinish.py](Tools/PearlFinish.py) adapts local UE Concept Car paint, flake normals and glass. The scene also uses the template's tire rubber and metal. [Studio.py](Tools/Studio.py) authored the hardware shader, emissive material and HDR environment. The stage uses area lighting, virtual shadow maps and Lumen with hardware ray tracing on supported systems.
- **Accuracy.** Tests verify the 2,690 mm wheelbase and 1,600 / 1,619 mm front / rear track. Body contours, internal castings, hose routes, shaft motion and separation paths remain illustrative. The model does not simulate hydraulic pressure, traction limits or Toyota control software. See the [assembly audit](Docs/XA50.md) for measured differences. Use Toyota service documentation for repairs.

## Render and verify

```powershell
.\Tools\Render.ps1 -Proof
.\Tools\Render.ps1 -TourCheck
.\Tools\Render.ps1 -Demo -FFmpeg 'C:\Tools\ffmpeg.exe'
.\Tools\Render.ps1 -FFmpeg 'C:\Tools\ffmpeg.exe'
.\Tools\Test.ps1
node --test Tools/ExportPearl.test.mjs
```

**Proof** checks assembly reset and writes 25 PNGs. **TourCheck** writes 26 sample frames. **Demo** renders a 16-second loop without the interface and writes **Saved/Toyota-RAV4-XA50.gif**. The movie run writes 3,576 JPEGs in **Saved/Captures** at 24 fps and muxes the stereo mix, captions and chapters into **Saved/Pearl.mp4** at 1920 x 1080. Each mode reuses its own filenames. Use `-SkipBuild` with an up-to-date editor module.

The Unreal tests check the crank over 720 degrees, power-split gear speeds, wheel rotation, steering, cooling and brake motion. See **Saved/MotionReport**. The geometry tests use Node 22.15 or newer and read the exported model directly.

## Regenerate the geometry

Use a separate clean checkout of [Pearl Garage at 9082d7e](https://github.com/wyu6609/pearl-garage/tree/9082d7e3a9ee66c4d6d35e8b98d2ea5654bc35f9) and run `npm ci` there. Then run the following from the Unreal checkout.

```powershell
node Tools/ExportPearl.mjs ..\pearl-garage
node --test Tools/ExportPearl.test.mjs
```
