# 2022 RAV4 Hybrid SE AWD | Previous build review

This page records the baseline before the [mechanical detail update](MechanicalDetail.md). Counts and captures below refer to the earlier Windows build.

Open **Windowed.cmd** in the new Windows folder for the viewer. Press **T** for the documentary or **D** for the city stop. The grid stays on the studio floor as the camera moves. The public beta and the older local builds are unchanged.

## What to look for

![Assembled and cutaway, before on the left and after on the right](Before-After.jpg)

The interactive view uses the same Original Pearl body. The importer found 136 inward-facing exterior sections containing 40,352 triangles. Correcting winding and normals restores light on the roof skin and pillars without painting over the moonroof, seals or rails. See [materials, lighting actors and path tracing](Studio.md) and the [50 mm studio frame](RAV4-Studio.png).

![Front and rear suspension before and after](Suspension-comparison.jpg)

The earlier render used a single saturated blue material. The [revised front strut and rear shock assemblies](Suspension.md) use blue front strut housings, black coils, dark rear shocks, rubber boots, plated hardware and polished rods. The owner identified the front housings as blue. The exact shade is an estimate. The front knuckle has a bearing bore, two clevis ears and two aligned fasteners. The rear spring sits inboard of the carrier-mounted shock.

## How the documentary changed

[Watch the 13-second crankshaft sequence](Crankshaft-demo.mp4)

![Original at 19 s, corrected at 19 s, carrier at 21 s and planet gears at 22.5 s](Crankshaft.jpg)

At **00:18**, the old shot jumped straight to the four planet gears. The power-split filter excluded the engine and its cutaway hid the input hub and carrier. The new shot temporarily shows 61 batches on the same axis. It follows the main journals to the damper, reveals the carrier rim and only then cuts to the gears. The camera and leader follow the narration. The crank, carrier, pins and gear rotations follow the [shared drivetrain model](HybridModel.md). The regular power-split inspector retains its original assembled and cutaway behavior.

The schematic closes a 6.5 mm gap at the crank output and a 2 mm gap at the carrier pins. The stepped hub sits in the damper bore. These measurements apply only to the source mesh.

At **02:10**, the film contrasts friction heating with energy recovery and compares EPA ratings. At **02:29**, it returns to the opening red light, follows energy to the battery, and explains the next launch as the car reassembles. In English, the comparison speaker hands back to the opening narrator. The Mandarin version uses all 37 existing Pearl Garage voice clips, with the comparison and conclusion aligned to the Unreal chapter order. The MP4 has English graphics and selectable narration and subtitles. The live viewer also translates the interface. [Film and scripts](../README.md) · [EPA comparison](https://www.toyota.com/content/dam/toyota/brochures/pdf/2022/rav4_ebrochure.pdf#page=25) · [Hybrid operation](Hybrid.md)

## Inspect a moving shot

During playback, hold the left button to orbit, or drag with the right button, middle button or Shift + left button to pan. The wheel zooms. Captions, narration and part motion hold their position together. Let go to resume, or wait 0.28 seconds after scrolling. The camera blends back over 0.65 seconds. **Space** latches a pause until you press it again.

## Verification

Local Win64 Shipping build `20261228-003806-684` uses Unreal Engine 5.9. These checks test the teaching model and playback. They do not validate the behavior of a real vehicle.

| Check | Observed result |
| --- | --- |
| Offline assets | 40 / 40 checks passed. The manifest, geometry, contact alignments, color values, captions, localization and MP4 tracks were checked. |
| Unreal automation | 11 / 11 motion tests passed, including the shaft-speed identity and electrical and mechanical balances over 12,000 samples at five initial charges. |
| Camera | A live controller test held the crankshaft and timeline still while the camera moved, resumed the same audio stream on release and preserved a manual pause through a language change. |
| Documentary | 4,056 frames, 1,920 × 1,080, 24 fps, 169 seconds, nine chapters. All video and five stereo AAC tracks decoded to the end. Five subtitle streams are present. |
| Windows | All five tests returned 0. The 60 captures include 35 inspection views, eight city-stop checkpoints, eight part and download checks, four [camera frames](Tour-camera.jpg) and five live language changes including [Mandarin](Mandarin.jpg). Both saved MP4s matched the master by SHA-256. |

Reproduction commands are in the [project README](../README.md). The test launches a separate instance and uses scripted controller commands. A test pass does not guarantee a particular frame rate on other hardware.

## Accuracy limits

The exported mesh contains 1,560,915 triangles in 17,654 ranges, mapped to 2,034 catalog entries. Geometry reuse and grouping make that count unsuitable as a Toyota parts inventory. Wheelbase and tracks match the targets in [XA50 dimensions](XA50.md). The model envelope still differs from published dimensions by about +40 mm length, +63 mm body width and +54 mm height including the antenna. Measurement conventions and attachments matter.

Toyota CAD, a measured scan, VIN-selected service drawings, spring and tire data, engine maps and control software were unavailable. The [hybrid model](HybridModel.md) records published specifications, conflicts, estimated limits and units. Charge evolves in the lesson. The isolated component shots use prescribed operating points at 28 or 42 km/h. No vehicle-level 1:1 or real-world performance claim is made.
