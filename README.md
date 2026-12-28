# Toyota RAV4 5th Gen Hybrid

Explore the **2022 RAV4 Hybrid SE AWD (XA50)** in Unreal Engine 5.9. The Pearl Garage preset opens fully assembled. Pull the body apart, reveal the running chassis and follow the path from the front motor back to the battery.

**[Download the interactive Windows app (ZIP, 468 MB)](https://github.com/wyu6609/pearl_unreal_engine/releases/download/v0.1.0-beta.1/Pearl-RAV4-Hybrid-Windows-x64.zip)** · [Release notes](https://github.com/wyu6609/pearl_unreal_engine/releases/tag/v0.1.0-beta.1) · [SHA-256 checksum](https://github.com/wyu6609/pearl_unreal_engine/releases/download/v0.1.0-beta.1/Pearl-RAV4-Hybrid-Windows-x64.zip.sha256)

Windows x64 preview · DirectX 12 and Shader Model 6 · No Unreal Editor installation required

**[Watch the original English preview on Google Drive](https://drive.google.com/file/d/1AibS68XgNEFocaxUq6F9ICtFxZce2eHf/view?usp=sharing)** · 2 min 29 s · 1080p

**[Download the updated documentary](Docs/Toyota-RAV4-XA50.mp4)** · 2 min 49 s · 1080p · English and Cantonese · English and Simplified Chinese subtitles

[![Watch the documentary. The RAV4 body and hybrid drivetrain separate and reassemble in this animated preview.](Docs/Toyota-RAV4-XA50.gif)](https://drive.google.com/file/d/1AibS68XgNEFocaxUq6F9ICtFxZce2eHf/view?usp=sharing)

[Open the GIF](Docs/Toyota-RAV4-XA50.gif) | [English subtitles](Docs/Toyota-RAV4-XA50.srt) | [简体中文字幕](Docs/Toyota-RAV4-XA50.zh-Hans.srt) | [XA50 measurements and sources](Docs/XA50.md) | [Hybrid system](Docs/Hybrid.md)

## Launch on Windows

1. Download [Pearl-RAV4-Hybrid-Windows-x64.zip](https://github.com/wyu6609/pearl_unreal_engine/releases/download/v0.1.0-beta.1/Pearl-RAV4-Hybrid-Windows-x64.zip) and choose **Extract All**. Allow about 670 MB for the extracted folder.
2. Open **Windows** and double-click **Pearl.exe**. Keep the folder together. **Windowed.cmd** forces a 1280 x 720 window if a previous install saved a fullscreen preference.
3. Click a part to learn what it does. Press **C** to reveal the drivetrain, **D** to try a city stop or **T** to watch the documentary.

If Windows reports a missing Visual C++ runtime, the ZIP includes the installer. See the [Windows quick start](Docs/Windows.md) for its location and the full controls. This preview has been tested on one Windows PC.

**From a source checkout**

Double-click **Preview.cmd**. The launcher builds PearlEditor, copies the installed Concept Car materials into an ignored project folder, prepares pearl paint and tinted glazing, then opens the app. The first run compiles shaders. Use **Play documentary** or **T** for the narrated tour. To start directly in the tour, use `Preview.cmd -Documentary`.

**English is the default.** Click **简体中文** or press **L** for a Simplified Chinese interface, Cantonese narration and Simplified Chinese subtitles. Switching back to English keeps your place, even while paused. Press **S** to toggle subtitles. Launch directly in Cantonese with `Preview.cmd -Documentary -Cantonese`.

- Install Unreal Engine 5.9 with **Templates and Feature Packs**, DX12 and Shader Model 6 support. The development build used MSVC 14.44, Windows SDK 10.0.26100 and UE 5.9.0.
- The Windows viewer reads the checked-in geometry, studio environment and audio locally. It needs no Node installation or web server.
- In Unreal Editor, use **Play** from Entry after setup. The studio is created at runtime. **Pearl.uproject** preserves the original module and asset paths.
- For a custom engine location, run `.\Tools\Build.ps1 -EngineRoot 'D:\Epic\UE_5.9' -Launch` in PowerShell.

## Try a city stop

Press **D** from the viewer or run `Preview.cmd -CityStop`. Press **Enter** for a 22-second replay, or take over at any time with the pedal sliders. The cutaway starts fully assembled. The same 120 Hz simulation drives the pedals, crank, wheels, diagram and power-flow markers.

| Action | Look for |
| --- | --- |
| Hold **W** or **Up** | The front motor launches the car while the crank stays still. Keep pressing to bring in the engine. The replay includes a separate rear-assist example. |
| Release, then hold **S** or **Down** | Watch the wheels slow. Green pulses return to the battery. The amber bar rises when friction brakes contribute. Braking takes priority over acceleration. |
| Drag a pedal slider | Set travel directly. Release it to lift off. |
| Press **Space**, **R** or **D** | Pause, reset to rest or return to the assembled car. Press **L** for Simplified Chinese. |

This warm-start example assumes available battery capacity. It illustrates energy flow with slowed mechanical motion. The pedal response and braking split are illustrative and have no Toyota calibration data behind them. The electrical markers disappear at rest, when coasting, with the body on or from 8% separation.

![City Stop shows green energy markers returning from the front motor to the battery during braking.](Docs/CityStop.png)

## Inspect the car

All **24 views** open at **0% separation**, fully assembled with covers in place. Drag the bottom slider to separate the parts. Selecting the same view again resets the camera and assembly.

**Click a surface on the model** to see the part's name and what it does. Try **Engine**, press **C** to see inside and **Space** to pause, then click a piston. The marker follows the surface through assembly and hides if another part blocks it. Press **L** to switch languages with the card open.

The inspector maps 17,654 mesh ranges to 2,034 authored component entries in English and Simplified Chinese. Repeated shapes can share one explanation. Some entries describe a group, such as the hood and insulation. The labels describe this educational model and are not Toyota service part numbers.

![A marker on a piston points to a card explaining how a compression ring limits gas leakage.](Docs/Part-inspector.png)

| Control | Action |
| --- | --- |
| Drag / mouse wheel | Orbit / zoom |
| Click a part / click empty space | Show a name and description / dismiss the card |
| Arrow keys | Previous or next view. In City Stop, Up and Down operate the pedals. |
| A / E | Assemble / explode |
| C | Toggle the cutaway in supported views |
| P | Cycle or hold the accelerator in views 21 and 22. Drag the pedal travel slider for manual control. |
| L / S | Switch interface and narration language / toggle film subtitles |
| Space | Pause or resume animation and narration |
| O / R | Toggle auto orbit / reset the view |
| T / H | Play or stop the documentary / hide or show controls |
| Esc | Dismiss an open part card, then leave City Stop or quit from the viewer |

| Select | Look for |
| --- | --- |
| [Full vehicle](Docs/Original.jpg) | Press **E** for the [exploded view](Docs/Exploded.jpg). Press **A**, then **C** for the [running chassis](Docs/Cutaway.jpg). |
| [Engine](Docs/Engine.jpg) | Press **C** to see the crankshaft, connecting rods, pistons, camshafts and timing chain. [Cooling and manifold notes](Docs/EngineDetails.md) |
| [Hybrid system](Docs/Hybrid.jpg) | Cyan pulses show drive power. Open [Energy recovery](Docs/Recovery.jpg) for green pulses returning to the pack. The pulses fade as the harness separates. |
| [Front suspension](Docs/Front-suspension.jpg) and [rear suspension](Docs/Rear-suspension.jpg) | Compare a spring around a front strut with a separate rear shock and coil. [Mounting details](Docs/Suspension.md) |
| [Steering](Docs/Steering.jpg) | Follow the handwheel, shafts and tie rods. **C** uncovers the [rack and electric assist](Docs/Steering-internals.jpg). |
| [Brake controls](Docs/Brake-controls.jpg) | Follow the pedal to the master cylinder and [actuator](Docs/Actuator.jpg). In **Wheels & brakes**, press **C** to inspect the left front disc, caliper and pads. |
| [Cabin & cargo](Docs/Cabin.jpg) | Press **C** for the [second row](Docs/Second-row.jpg) with its center belt, rear console vents and two USB-C ports. |
| [Cooling](Docs/Cooling.jpg) | Follow the heater pipes through the firewall to the cabin core. **C** reveals the [pump and thermostat](Docs/Coolant-pump.jpg). [Cooling circuit](Docs/EngineCoolant.md) |
| [Accelerator](Docs/Accelerator.jpg) | Watch the [dual sensors](Docs/Accelerator-sensor.jpg) respond to the pedal. Press **E** for an [exploded view](Docs/Accelerator-exploded.jpg). |
| [Pedals & ECU](Docs/Pedals-ECU.jpg) | Trace six wires from the pedal sensor to the hybrid controller. [How power is requested](Docs/Accelerator.md) |
| [Fuel injection](Docs/Fuel-injection.jpg) | Compare the port and direct injectors and trace the two rails back to the pump and supply line. [D-4S details](Docs/FuelDetails.md) |
| [Wipers & washers](Docs/Wipers.jpg) | **C** isolates the [front motor, pivots and linkage](Docs/Wiper-linkage.jpg). |

## Documentary

Press **T** to play the tour. Animated diagrams follow the path from the accelerator to the hybrid controller, through the drivetrain and back to the battery during braking. The closing chapter compares friction braking and regeneration on a city drive.

[![The Simplified Chinese interface with Cantonese narration and matching subtitles](Docs/Cantonese.jpg)](Docs/Toyota-RAV4-XA50.mp4)

The [MP4](Docs/Toyota-RAV4-XA50.mp4) has nine chapters, two narration tracks and two subtitle tracks. Select the audio and subtitles separately in a compatible player. The graphics in the video are in English. The Unreal viewer switches the graphics, voice and captions together. The English narration uses the revised 1.2× pace. A second speaker reads the final gasoline-model estimate.

| Start | Chapter | Start | Chapter |
| --- | --- | --- | --- |
| 0:00 | Engine and crankshaft | 1:17 | Front struts and rear shocks |
| 0:18 | Power split and eCVT | 1:35 | Electric power steering |
| 0:38 | Battery, inverter and MG2 | 1:52 | Hydraulic brake controls |
| 0:57 | Accelerator and electric AWD | 2:10 | Regenerative braking |
| | | 2:29 | Hybrid SE vs. gasoline XLE AWD |

Toyota’s [2022 U.S. brochure](https://www.toyota.com/content/dam/toyota/brochures/pdf/2022/rav4_ebrochure.pdf#page=25) lists EPA city/highway estimates of **41/38 mpg** for the Hybrid SE AWD and **27/33 mpg** for the gasoline XLE AWD. Regeneration contributes to the difference. Engine efficiency, control strategy and operating conditions also matter.

## What the model reproduces

- **Geometry.** The [Pearl Garage source](https://github.com/wyu6609/pearl-garage/blob/9082d7e3a9ee66c4d6d35e8b98d2ea5654bc35f9/src/model/exploded.js) supplies Original Pearl. The exporter omits the optional black roof spoiler, retains the factory roof cap and adds suspension, cooling, steering and brake detail. Its 69 exported groups contain 1,540,683 triangles across 17,654 mesh ranges. These counts describe rendering geometry. They do not establish a Toyota parts count. The binary stores vertices and indices. The manifest preserves part names and separation vectors.
- **Motion.** [PearlMotion.cpp](Source/Pearl/PearlMotion.cpp) uses slider-crank geometry, valve timing, a circulating timing chain, planetary speed relationships and front and rear reductions. The steering linkage, accelerator and brake pedal use explicit pivot points. The steering shaft drives two universal joints. The accelerator tread moves the follower rod and sensor rotor. The shell separates by prescribed translations.
- **Rendering.** [PearlFinish.py](Tools/PearlFinish.py) adapts local UE Concept Car paint, flake normals and glass. The scene also uses the template's tire rubber and metal. [Studio.py](Tools/Studio.py) authored the hardware shader, emissive material and HDR environment. The stage uses area lighting, virtual shadow maps and Lumen with hardware ray tracing on supported systems.
- **Accuracy.** Tests verify the 2,690 mm wheelbase and 1,600 / 1,619 mm front / rear track. Body contours, internal castings, hose routes, shaft motion and separation paths remain illustrative. The model does not simulate hydraulic pressure, traction limits or Toyota control software. See the [assembly audit](Docs/XA50.md) for measured differences. Use Toyota service documentation for repairs.

## Render and verify

```powershell
.\Tools\Render.ps1 -Proof
.\Tools\Render.ps1 -TourCheck
.\Tools\Render.ps1 -Demo -FFmpeg 'C:\Tools\ffmpeg.exe'
.\Tools\Render.ps1 -FFmpeg 'C:\Tools\ffmpeg.exe'
.\Tools\Test.ps1
node --test Tools/*.test.mjs
```

**Proof** checks assembly reset and writes 35 PNGs. **TourCheck** writes 31 sample frames. Add `-Cantonese` to inspect the Chinese overlays. **Demo** renders a 16-second loop without the interface and writes **Saved/Toyota-RAV4-XA50.gif**. The movie run writes 4,056 JPEGs in **Saved/Captures** at 24 fps and muxes both stereo mixes, captions and chapters into **Saved/Pearl.mp4** at 1920 x 1080. Each mode reuses its own filenames. Use `-SkipBuild` with an up-to-date editor module.

The Unreal tests check the crank over 720 degrees, power-split gear speeds, wheel rotation, steering, cooling, brake motion and picking overlapping parts. See **Saved/MotionReport**. The Node tests use Node 22.15 or newer and read the shipped geometry, part catalogs, blade profiles, audio, subtitles and chapter markers directly.

## Build and check a standalone ZIP

For a Windows download, run `.\Tools\Package.ps1 -Configuration Shipping` from the repository root. Attach the ZIP and its matching `.sha256` file from `Saved/Packages/<timestamp>/Shipping` to the GitHub release for the tested commit. GitHub's automatic source archives omit the built application.

Test a fresh extraction first. Keep the entire **Windows** folder together. Run **Pearl.exe** for the interactive viewer or **Windowed.cmd** for a forced 1280 x 720 window. The included [quick start](Docs/Windows.md) lists the controls and runtime installer.

With the Windows development prerequisites above, run these commands from the checkout. Each build receives a new folder under `Saved/Packages`. The archive includes a start guide and the x64 runtime installer. A SHA-256 checksum is written beside each ZIP. The source repository excludes generated builds.

```powershell
.\Tools\Package.ps1
# Supply the top-level Pearl.exe from each extracted archive.
.\Tools\TestPackage.ps1 -Executable 'C:\RAV4 Test\Development\Windows\Pearl.exe' -Configuration Development -Lesson -Parts
.\Tools\TestPackage.ps1 -Executable 'C:\RAV4 Test\Shipping\Windows\Pearl.exe' -Configuration Shipping -Lesson -Parts
```

The test launches the application four times. It checks 35 inspection images, eight city-stop checkpoints, six part selections and a live language switch with two screenshots. Use an active audio device. The Development run saves a CPU, frame and GPU trace. See the [MVP plan](Docs/MVP.md) and [build verification record](Docs/Validation.md).

## Regenerate the geometry

Use a separate clean checkout of [Pearl Garage at 9082d7e](https://github.com/wyu6609/pearl-garage/tree/9082d7e3a9ee66c4d6d35e8b98d2ea5654bc35f9) and run `npm ci` there. Then run the following from the Unreal checkout.

```powershell
node Tools/ExportPearl.mjs ..\pearl-garage
node --test Tools/*.test.mjs
```

When a source section changes, update the matching `Content/Pearl/Data/Parts-*.tsv` entry. The six tab-separated fields are the original group ID, original name, English label, Simplified Chinese label, English explanation and Simplified Chinese explanation. Save as UTF-8 without a header. The coverage test checks every ID and name before the viewer remaps groups for filtering.
