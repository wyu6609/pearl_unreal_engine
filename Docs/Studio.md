# RAV4 studio

## Perspective grid

The floor material evaluates the grid from world coordinates in centimetres. One small cell is 50 cm across. Every fourth line marks 2 m. Pixel derivatives control the width of each axis independently, so lines recede with the perspective of the camera. A distance fade softens the horizon, and the lines dim under the vehicle and during close inspection. The photographic render disables the grid.

## Studio recipe

[StudioFinishes.py](../Tools/StudioFinishes.py) derives materials from the locally installed Epic Concept Car assets. The stage and light components live in [PearlStudio.cpp](../Source/Pearl/PearlStudio.cpp). The HDR environment comes from [Softboxes.py](../Tools/Softboxes.py). An HDRI skylight and a custom seamless cyclorama provide the backdrop.

| Surface | Settings |
| --- | --- |
| White body | Clear Coat 1.00, coat roughness 0.05, base roughness 0.26, metallic 0.19, flake normal intensity 0.12 and tiling 9 under the coat |
| Glass | Thin Translucent, per-pixel surface lighting, IOR 1.52, specular 0.532, surface coverage 0.72, roughness 0.045, tint 0.21 for windshield and side glass, 0.52 for privacy glass |
| Wheel arches and bumper | Satin finish with micro-grain and roughness 0.40 |
| Tires | Roughness 0.65, procedural grain and dust |
| Hardware | M_PearlMachined uses per-part metal and roughness values, filtered cast pores, machining marks, a cavity mask and polished edges. See the [mechanical finish settings](MechanicalDetail.md). |
| Studio floor | Mottled concrete with base roughness 0.59, grain, tire contact and underbody shadows. Part inspection increases base roughness to 0.82 and adds a footprint shadow |

| Light | Dimensions | Intensity |
| --- | --- | --- |
| Studio skylight | 4,096 × 2,048 RGBE source, 1,024 cube resolution | .95 |
| Warm overhead key | 590 × 275 cm | 121 cd |
| Cool rim | 532 × 85 cm | 117 cd |
| Side strip | 444 × 54 cm | 26 cd |
| Underbody fill | 280 × 95 cm | 14 cd |
| Front fill | 285 × 95 cm | 42 cd |
| Interior point light | 18 cm source radius, 106 cm attenuation radius | 3.2 cd |

The importer checks outward-facing paint and glass sheets, reverses triangle winding and surface normals where needed and preserves the original vertices, pivot positions and part IDs. The roof panel and upper A-pillars share the body finish. The moonroof and its seals retain their own finishes.

The key, rim and cabin fill cast shadows. The key and rim use 2.6 cm contact shadows. The cabin light sits under the headliner and switches off in cutaway and exploded views.

### Reproduce the image and checks

Run these in Windows PowerShell from the project root with Unreal 5.9 installed.

```powershell
.\Tools\Render.ps1 -Photo
.\Tools\Test.ps1 -SkipBuild
node --test Tools/*.test.mjs
.\Tools\TestPackage.ps1 -Executable 'C:\path\to\Windows\Pearl.exe' -Configuration Shipping -Camera -Lesson -Parts
```

[The photo camera](../Source/Pearl/PearlPhoto.cpp) sits 76 cm above the floor at a front three-quarter angle. Its 36 × 20.25 mm filmback, 50 mm lens and f/2.8 aperture focus on the front quarter at 5.79 m. The frozen DX12 path-traced capture requests 256 samples per pixel, six bounces and denoising. The real-time viewer uses Lumen.

The camera test exercises drag, pan and zoom during narration and checks that the clock and crankshaft freeze during inspection. The language test changes tracks while playing and paused. Use an active audio device for both checks.
