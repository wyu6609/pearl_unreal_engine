# Toyota RAV4 5th Gen Hybrid

Explore the **2022 RAV4 Hybrid SE AWD (XA50)** in Unreal Engine 5.9. The Pearl Garage preset opens fully assembled. Pull the body apart, reveal the running chassis and follow the path from the front motor back to the battery.

**[Download the interactive Windows app (ZIP, 468 MB)](https://github.com/wyu6609/pearl_unreal_engine/releases/download/v0.1.0-beta.1/Pearl-RAV4-Hybrid-Windows-x64.zip)** · [Release notes](https://github.com/wyu6609/pearl_unreal_engine/releases/tag/v0.1.0-beta.1) · [SHA-256 checksum](https://github.com/wyu6609/pearl_unreal_engine/releases/download/v0.1.0-beta.1/Pearl-RAV4-Hybrid-Windows-x64.zip.sha256)

Windows x64 preview · DirectX 12 and Shader Model 6 · No Unreal Editor installation required

**Beta 1** is the earlier Windows download. Build **main** for the detailed mechanical model, perspective grid, new studio finishes, five narration options, camera controls during the film, **Why it matters** on part cards and offline MP4 downloads.

**[Watch the RAV4 Hybrid 3D animation demo on YouTube](https://youtu.be/c2GshhDHSIA)**

**[Download the updated documentary](Docs/Toyota-RAV4-XA50.mp4)** · 2 min 49 s · 1080p · English, Mandarin, Cantonese, Hindi and Bangla · five subtitle tracks

[![Watch the animation on YouTube. The RAV4 body and hybrid drivetrain separate and reassemble.](Docs/Toyota-RAV4-XA50.gif)](https://youtu.be/c2GshhDHSIA)

[Open the GIF](Docs/Toyota-RAV4-XA50.gif) | [English subtitles](Docs/Toyota-RAV4-XA50.srt) | [简体中文字幕](Docs/Toyota-RAV4-XA50.zh-Hans.srt) | [XA50 measurements and sources](Docs/XA50.md) | [Hybrid system](Docs/Hybrid.md)

## Mechanical close-ups

![Earlier and updated Unreal captures of the front strut hardware, power split and rear motor](Docs/Mechanical-detail.jpg)

The left column shows the earlier model. The right column shows the current model under the same studio lights. [Geometry, surface finishes and limits](Docs/MechanicalDetail.md) | [Export Nanite meshes](Docs/Nanite.md)

## Estimated system requirements

These estimates target **30 FPS at 1280 × 720** in the standalone Windows viewer. Only a PC with an Intel Core i7-13700K, 32 GB of RAM and an RTX 5080 has been tested. Performance on the suggested hardware below remains unverified.

| Component | Suggested minimum |
| --- | --- |
| Operating system | Windows 11, 64-bit |
| Processor | Intel Core i5-12400 or AMD Ryzen 5 5600 |
| Graphics | NVIDIA GeForce RTX 3060 12 GB (desktop) with DirectX 12 and Shader Model 6 support |
| Memory | 16 GB RAM |
| Storage | 2 GB free on an SSD for the ZIP, extracted app and a saved copy of the film |

## Launch on Windows

1. Download [Pearl-RAV4-Hybrid-Windows-x64.zip](https://github.com/wyu6609/pearl_unreal_engine/releases/download/v0.1.0-beta.1/Pearl-RAV4-Hybrid-Windows-x64.zip) and choose **Extract All**. Allow about 670 MB for the extracted folder.
2. Open **Windows** and double-click **Pearl.exe**. Keep the folder together. **Windowed.cmd** forces a 1280 x 720 window if a previous install saved a fullscreen preference.
3. Click a part to learn what it does. Press **C** to reveal the drivetrain, **D** to try a city stop or **T** to watch the documentary.

If Windows reports a missing Visual C++ runtime, the ZIP includes the installer. See the [Windows quick start](Docs/Windows.md) for its location and the full controls. This preview has been tested on one Windows PC.

**From a source checkout**

Double-click **Preview.cmd**. The launcher builds PearlEditor, copies the installed Concept Car materials into an ignored project folder, prepares pearl paint and tinted glazing, then opens the app. The first run compiles shaders. Use **Play documentary** or **T** for the narrated tour. To start directly in the tour, use `Preview.cmd -Documentary`.

**English is the default.** Open the language dropdown and choose **中文 · 普通话** for Mandarin or **中文 · 粤语** for Cantonese. Both use Simplified Chinese menus, part cards and subtitles. Choose **हिन्दी** for Hindi or **বাংলা** for Bangla from Bangladesh. Use the arrow keys and Enter with the menu open or press **L** to cycle languages. Switching keeps your place, even while paused. Press **S** to toggle film subtitles. Start the film in Mandarin with `Preview.cmd -Documentary -Mandarin` or Cantonese with `Preview.cmd -Documentary -Cantonese`.

**Download MP4** saves a clean 1080p copy of the complete documentary to Windows Downloads, even offline. Click **Show in folder** to locate it. Each copy includes all five narration and subtitle tracks. A repeat download adds a number to the filename. The button saves the finished film and does not record the desktop.

- Install Unreal Engine 5.9 with **Templates and Feature Packs**, DX12 and Shader Model 6 support. The development build used MSVC 14.44, Windows SDK 10.0.26100 and UE 5.9.0.
- The Windows viewer reads geometry, the studio environment and audio locally. The first editor build generates the studio HDRI and materials. The packaged application needs no Node installation or web server.
- In Unreal Editor, use **Play** from Entry after setup. The studio is created at runtime. **Pearl.uproject** preserves the original module and asset paths.
- For a custom engine location, run `.\Tools\Build.ps1 -EngineRoot 'D:\Epic\UE_5.9' -Launch` in PowerShell.

[Mechanical detail and checks](Docs/MechanicalDetail.md) | [Previous build and before/after views](Docs/Realism.md)

## Studio grid

The viewer and the documentary use a grid anchored to the studio floor. The 50 cm squares and stronger 2 m lines provide a size reference as you orbit and zoom. Line contrast drops in part close-ups and the grid fades toward the horizon. The photographic still keeps a clean studio floor.

## Studio photography

![Path-traced XA50 at headlight height](Docs/RAV4-Studio.png)

Use `Tools/Render.ps1 -Photo` with a DXR-capable GPU and the editor installed. This writes a 2560 × 1440 PNG to `Saved/Captures`. The viewer uses the real-time renderer. See [lighting and material details](Docs/Studio.md).

## Try a city stop

Press **D** from the viewer or run `Preview.cmd -CityStop`. Press **Enter** for a 22-second replay, or take over at any time with the pedal sliders. The cutaway starts fully assembled. The same 120 Hz simulation drives the pedals, crank, wheels, diagram and power-flow markers.

| Action | Look for |
| --- | --- |
| Hold **W** or **Up** | The front motor launches the car while the crank stays still. Keep pressing to bring in the engine. The replay includes a separate rear-assist example. |
| Release, then hold **S** or **Down** | Watch the wheels slow. Green pulses return to the battery. The amber bar rises when friction brakes contribute. Braking takes priority over acceleration. |
| Drag a pedal slider | Set travel directly. Release it to lift off. |
| Press **Space**, **R** or **D** | Pause, reset to rest or return to the assembled car. Press **L** to cycle languages. |

This warm-start example assumes available battery capacity. It illustrates energy flow with slowed mechanical motion. The pedal response and braking split are illustrative and have no Toyota calibration data behind them. The electrical markers disappear at rest, when coasting, with the body on or from 8% separation.

![City Stop shows green energy markers returning from the front motor to the battery during braking.](Docs/CityStop.png)

## Inspect the car

All **24 views** open at **0% separation**, fully assembled with covers in place. Drag the bottom slider to separate the parts. Selecting the same view again resets the camera and assembly.

**Click a surface on the model** to see the part's name and what it does. Try **Engine**, press **C** to see inside and **Space** to pause, then click a piston. The marker follows the surface through assembly and hides if another part blocks it. Press **L** to switch languages with the card open.

Each card gives the part's function and explains **Why it matters** to the system. For example, the compression ring limits gas leakage so more combustion pressure can turn the crankshaft.

The inspector maps 17,654 mesh ranges to 2,034 authored component entries in English, Simplified Chinese, Hindi and Bangla. Repeated shapes can share one explanation. Some entries describe a group, such as the hood and insulation. The labels describe this educational model and are not Toyota service part numbers.

![A marker on the hood points to its part card showing the name, function and significance.](Docs/Part-inspector.png)

| Control | Action |
| --- | --- |
| Drag / mouse wheel | Orbit / zoom |
| Right-drag, middle-drag or Shift+left-drag during the film | Pan the camera |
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

Press **T** to play the tour. **Hold and drag** to pause the film and orbit, or right-drag to pan. Scroll to zoom. Release to continue from the same moment, with a 0.28-second idle delay for the wheel. The camera returns to the moving shot over 0.65 seconds. **Space** keeps the film paused through camera adjustments. These controls work in the interactive viewer. The downloaded MP4 uses the original camera path.

At **00:18**, [follow the crankshaft](Docs/Crankshaft-demo.mp4) past the damper to the planet carrier before the camera reveals the four planet gears. Animated diagrams follow the path from the accelerator to the hybrid controller, through the drivetrain and back to the battery during braking. The city comparison comes before the closing chapter. The film returns to its opening red light, follows the energy back into the battery and shows how it helps the next start.

[![Mandarin narration with Simplified Chinese captions in the Unreal viewer](Docs/Mandarin.jpg)](Docs/Toyota-RAV4-XA50.mp4)

[Language menu](Docs/Languages.jpg) · [Cantonese playback](Docs/Cantonese.jpg) · [Mandarin subtitle file](Docs/Toyota-RAV4-XA50.cmn-Hans.srt)

The [MP4](Docs/Toyota-RAV4-XA50.mp4) has nine chapters, five narration tracks and five subtitle tracks. Select the audio and subtitles separately in a compatible player. The graphics in the video are in English. The Unreal viewer switches the graphics, voice and captions together. The English narration uses the revised 1.2× pace. A guest voice introduces the fuel comparison. The original narrator closes the film. The U.S. [EPA model table](https://www.fueleconomy.gov/feg/bymodel/2022_Toyota_RAV4.shtml) supplies the comparison figures.

| Start | Chapter | Start | Chapter |
| --- | --- | --- | --- |
| 0:00 | Engine and crankshaft | 1:17 | Front struts and rear shocks |
| 0:18 | Power split and eCVT | 1:35 | Electric power steering |
| 0:38 | Battery, inverter and MG2 | 1:52 | Hydraulic brake controls |
| 0:57 | Accelerator and electric AWD | 2:10 | Hybrid SE vs. gasoline XLE AWD |
| | | 2:29 | From the red light to the next start |

Toyota’s [2022 U.S. brochure](https://www.toyota.com/content/dam/toyota/brochures/pdf/2022/rav4_ebrochure.pdf#page=25) lists EPA city/highway estimates of **41/38 mpg** for the Hybrid SE AWD and **27/33 mpg** for the gasoline XLE AWD. Regeneration contributes to the difference. Engine efficiency, control strategy and operating conditions also matter.

## What the model reproduces

- **Geometry.** The [Pearl Garage source](https://github.com/wyu6609/pearl-garage/blob/9082d7e3a9ee66c4d6d35e8b98d2ea5654bc35f9/src/model/exploded.js) supplies Original Pearl. The exporter omits the optional black roof spoiler, retains the factory roof cap and adds suspension, cooling, steering and brake detail. The 69 groups contain 3,131,339 triangles across 17,654 mesh ranges. These counts describe rendering geometry. They do not establish a Toyota parts count. The binary stores vertices and indices. The manifest preserves part names and separation vectors.
- **Hybrid simulation.** The [model and source notes](Docs/HybridModel.md) explain the mechanical and electrical balances, road loads, battery limits and uncertain inputs. The city lesson runs at 120 Hz. A steady-speed test stand powers the inspection views and film.
- **Motion.** [PearlMotion.cpp](Source/Pearl/PearlMotion.cpp) uses slider-crank geometry, valve timing, a circulating timing chain, planetary speed relationships and front and rear reductions. The steering linkage, accelerator and brake pedal use explicit pivot points. The steering shaft drives two universal joints. The accelerator tread moves the follower rod and sensor rotor. The shell separates by prescribed translations.
- **Rendering.** [StudioFinishes.py](Tools/StudioFinishes.py) adapts local UE Concept Car paint, flake normals and glass. Procedural rubber and satin finishes add micro-grain. [Softboxes.py](Tools/Softboxes.py) generates the studio HDRI. [Studio.py](Tools/Studio.py) authored the hardware shader, emissive material and HDR environment. The stage uses area lighting, virtual shadow maps and Lumen with hardware ray tracing on supported systems.
- **Accuracy.** Tests verify the 2,690 mm wheelbase and 1,600 / 1,619 mm front / rear track. Body contours, internal castings, hose routes, shaft motion and separation paths remain illustrative. The model omits hydraulic pressure and Toyota control software. See the [assembly audit](Docs/XA50.md) for measured differences. Use Toyota service documentation for repairs.

## Render and verify

```powershell
.\Tools\Render.ps1 -Proof
.\Tools\Render.ps1 -TourCheck
.\Tools\Render.ps1 -Demo -FFmpeg 'C:\Tools\ffmpeg.exe'
.\Tools\Render.ps1 -FFmpeg 'C:\Tools\ffmpeg.exe'
.\Tools\Test.ps1
node --test Tools/*.test.mjs
```

**Proof** checks assembly reset and writes 35 PNGs. **TourCheck** writes 34 sample frames. Add `-Mandarin` or `-Cantonese` to inspect the Chinese overlays. **Demo** renders a 16-second loop without the interface and writes **Saved/Toyota-RAV4-XA50.gif**. The movie run writes 4,056 JPEGs in **Saved/Captures** at 24 fps and muxes all five stereo mixes, captions and chapters into **Saved/Pearl.mp4** at 1920 x 1080. Each mode reuses its own filenames. Use `-SkipBuild` with an up-to-date editor module.

The Unreal tests check the crank over 720 degrees, power-split gear speeds, wheel rotation, steering, cooling, brake motion and picking overlapping parts. See **Saved/MotionReport**. The Node tests use Node 22.15 or newer and read the shipped geometry, part catalogs, blade profiles, audio, subtitles and chapter markers directly.

## Build and check a standalone ZIP

For a Windows download, run `.\Tools\Package.ps1 -Configuration Shipping` from the repository root. Attach the ZIP and its matching `.sha256` file from `Saved/Packages/<timestamp>/Shipping` to the GitHub release for the tested commit. GitHub's automatic source archives omit the built application.

Test a fresh extraction first. Keep the entire **Windows** folder together. Run **Pearl.exe** for the interactive viewer or **Windowed.cmd** for a forced 1280 x 720 window. The included [quick start](Docs/Windows.md) lists the controls and runtime installer.

With the Windows development prerequisites above, run these commands from the checkout. Each build receives a new folder under `Saved/Packages`. The archive includes a start guide and the x64 runtime installer. A SHA-256 checksum is written beside each ZIP. The source repository excludes generated builds.

```powershell
.\Tools\Package.ps1
# Supply the top-level Pearl.exe from each extracted archive.
.\Tools\TestPackage.ps1 -Executable 'C:\RAV4 Test\Development\Windows\Pearl.exe' -Configuration Development -Camera -Lesson -Parts
.\Tools\TestPackage.ps1 -Executable 'C:\RAV4 Test\Shipping\Windows\Pearl.exe' -Configuration Shipping -Camera -Lesson -Parts
```

With `-Camera -Lesson -Parts`, the suite launches the application five times. It checks four camera and playback captures, 35 inspection images, eight city-stop checkpoints, eight captures covering parts and downloads, and five language switches with screenshots. Both saved MP4s must match the master by SHA-256. Use an active audio device. The Development run saves a CPU, frame and GPU trace. See the [MVP plan](Docs/MVP.md) and [build verification record](Docs/Validation.md).

## Regenerate the geometry

Use a separate clean checkout of [Pearl Garage at 9082d7e](https://github.com/wyu6609/pearl-garage/tree/9082d7e3a9ee66c4d6d35e8b98d2ea5654bc35f9) and run `npm ci` there. Then run the following from the Unreal checkout.

```powershell
node Tools/ExportPearl.mjs ..\pearl-garage
node --test Tools/*.test.mjs
```

When a source section changes, update the matching `Content/Pearl/Data/Parts-*.tsv` entry. The eight tab-separated fields are the original group ID and name, then three English and Simplified Chinese pairs for label, function and system significance. Add the matching Hindi and Bangla pairs in `Parts-*.indic.tsv` in the same row order. Save as UTF-8 without a header. The coverage test checks every ID and name before the viewer remaps groups for filtering.

The [language list](Source/Pearl/PearlLanguages.h) controls menu order, names, narration labels and audio/caption file stems. A new language also needs translated interface and part text, a synchronized WAV/SRT pair and updated film tracks.
