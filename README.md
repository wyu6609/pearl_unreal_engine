# Toyota RAV4 5th Gen Hybrid

Explore the fifth-generation RAV4 **(XA50)** through a cutaway of the **2022 Toyota RAV4 Hybrid SE** in Unreal Engine 5.9 for Windows. Start with the Original Pearl preset from Pearl Garage, separate the vehicle, then inspect the engine, electrified transaxle, battery and independent rear drive.

[Watch the 36-second Unreal render](Docs/Pearl.mp4) · [How the hybrid works](Docs/Hybrid.md) · [Source geometry](https://github.com/wyu6609/pearl-garage/tree/9082d7e3a9ee66c4d6d35e8b98d2ea5654bc35f9)

![Toyota RAV4 5th Gen Hybrid opening sequence, rendered in Unreal Engine](Docs/Pearl.webp)

[Assembled](Docs/Original.jpg) · [Exploded](Docs/Exploded.jpg) · [Drivetrain cutaway](Docs/Cutaway.jpg) · [Hybrid energy flow](Docs/Hybrid.jpg)

## Launch

Double-click **Preview.cmd** in a local checkout. The launcher builds PearlEditor, copies the installed Concept Car materials into an ignored project folder, prepares pearl paint and transparent glazing, then opens the app. Allow extra time on the first run for shader compilation.

The Unreal project file remains **Pearl.uproject** so existing build scripts and asset paths continue to work.

- Windows, UE 5.9 with **Templates and Feature Packs**, DX12 and Shader Model 6.
- A compatible C++ toolchain. The development build used MSVC 14.44, Windows SDK 10.0.26100 and UE 5.9.0.
- The car data, lighting environment and custom materials are in the checkout. The runtime does not need Node, an external car model or a running web server.
- The studio is created when the game starts. In the editor use **Play** from the Entry map after setup. The editor viewport is empty before Play.

If UE is installed outside the launcher default or the registered 5.9 path, specify its directory in PowerShell.

```powershell
.\Tools\Build.ps1 -EngineRoot 'D:\Epic\UE_5.9' -Launch
```

## Inspect

The opening animation holds on the car and separates its parts over five seconds. Drag the bottom rail to any point. Select a component to isolate it and fit the camera. Use **Play tour** for a guided sequence through the running mechanisms.

| Control | Action |
| --- | --- |
| Drag / mouse wheel | Orbit / zoom |
| Arrow keys | Previous or next view |
| A / E | Assemble / explode the selected view |
| C | Toggle internal cutaway in supported views |
| 1 / 2 / 3 | Electric drive / hybrid acceleration / regenerative braking |
| Space | Pause or resume motion |
| O / R | Toggle turntable / reset the current view |
| T / H | Play or stop the tour / hide or show controls |
| Esc | Exit the standalone viewer |

In **Full vehicle**, press **C** to remove the exterior and cabin while keeping the drivetrain, suspension and wheels in place.

In **Hybrid system**, assemble the harness to see cyan pulses travel along the orange cables. Electric mode sends energy from the battery to the front power electronics. Hybrid mode adds the engine and rear assist. Regen sends energy back into the pack while the drivetrain continues rotating forward. The pulses fade as the harness disconnects.

![Running engine with the block and head lifted out of view](Docs/Engine.jpg)

## What drives the model

- **Geometry** comes from [Pearl Garage](https://github.com/wyu6609/pearl-garage/blob/9082d7e3a9ee66c4d6d35e8b98d2ea5654bc35f9/src/model/exploded.js). The exporter starts with the Original Pearl preset and omits the black roof spoiler. The model contains 55 groups and 1,305,517 triangles. A compact binary stores shared vertices and indices. The manifest preserves original part names and separation vectors.
- **Motion** uses a slider-crank model, cam drive, a circulating timing chain, valve motion, planetary speed relationships and front and rear reductions. The shell separates by prescribed rigid translations. See [PearlMotion.cpp](Source/Pearl/PearlMotion.cpp) for pivot locations and assumptions.
- **Rendering** uses the UE Concept Car library for clear coat, flake normals, glass, tire rubber and metal. [PearlFinish.py](Tools/PearlFinish.py) adjusts local material copies. [Studio.py](Tools/Studio.py) authored the included hardware shader, emissive material and studio HDR environment. The stage uses area lighting, virtual shadow maps and Lumen with hardware ray tracing on supported systems.
- **Limits** include approximate casings, illustrative gear and valve timing, simplified canvas decals and translated cargo panels. The drive modes demonstrate energy direction at reduced speed. Geometry and motion are illustrative. Use Toyota service documentation for repairs.

## Render a movie or inspect the frames

```powershell
.\Tools\Render.ps1 -Proof
.\Tools\Render.ps1 -FFmpeg 'C:\Tools\ffmpeg.exe'
```

The proof run writes 16 PNGs covering assembled, exploded and cutaway states plus every filter. The movie run writes 1,080 PNG frames under **Saved/Captures** at a fixed animation step of 1/30 second. FFmpeg with libx264 creates **Saved/Pearl.mp4** at 1920 x 1080. Repeat renders reuse these filenames. Use `-SkipBuild` with an up-to-date editor module.

## Test the motion

Run `.\Tools\Test.ps1` in PowerShell to check rod and piston alignment through 720 degrees of crank rotation and validate the planetary gear speeds in Unreal. The report is in **Saved/MotionReport**.

## Validate or regenerate the geometry

Run the independent asset tests using Node 22.15 or newer.

```powershell
node --test Tools/ExportPearl.test.mjs
```

To re-export, use a separate clean checkout of Pearl Garage pinned to the linked revision and run `npm ci` there first. Then run the following from the Pearl Unreal checkout.

```powershell
node Tools/ExportPearl.mjs ..\pearl-garage
node --test Tools/ExportPearl.test.mjs
```
