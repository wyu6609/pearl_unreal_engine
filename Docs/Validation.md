# Windows and City Stop verification

## Scope

The build uses the original [XA50 Unreal application at 992d1c4](https://github.com/wyu6609/pearl_unreal_engine/commit/992d1c44b5640b938dfae13a4273780d7a1772b4). The same project provides the packaged game, inspector, bilingual documentary and City Stop. The mesh, vehicle data, soundtracks and film do not change in this milestone.

The build host ran Windows 11 Pro 10.0.26300 with an i7-13700K, 32 GB RAM and RTX 5080, driver 32.0.16.2147. Tools included Unreal 5.9.0 CL 61469031, MSVC 14.44.35230, Windows SDK 10.0.26100, PowerShell 5.1 and Node 22.23.5.

## Baseline

A clean export of the pinned source, config and assets built on the same Windows host. It provisioned the Concept Car finishes from the installed templates. All 23 Node tests and four original Unreal motion tests passed. The viewer loaded 1,540,683 triangles, 3,528 rigid batches and 1,063 moving batches. There were 53 English and 37 Simplified Chinese caption cues. The language check resumed Cantonese, English and Cantonese at nonzero PCM offsets. The reference run wrote 35 PNGs and a CPU, frame and GPU trace. No missing vehicle assets were reported.

At 1600 x 900, the editor game process produced the first assembled proof image in approximately 21.8 seconds, including startup, a 60-frame warm-up, 14 pose frames and PNG output. The median game-thread Frame durations were 19.39 ms for the assembled car, 19.11 ms exploded and 10.78 ms in Hybrid system. The sample uses the middle 12 frames of each pose, excluding its first frame and the screenshot request. These short samples are diagnostic. They do not establish sustained frame rate, interactive latency or the performance goals in the [MVP plan](MVP.md).

## City Stop

Both new Unreal motion tests passed alongside the original four. The fixed-step simulation compares 30 and 60 fps for recorded inputs, held keys and direct pedal travel. It also checks repeated runs, pedal priority, coast, front motor generation, the crank and MG1 relationship, the brief rear-assist example, pause, input clearing and reset.

| Time | Expected state | Visible cable markers |
| --- | --- | --- |
| 0.5 s | Ready at rest | 0 |
| 4 s | Electric launch with stationary crank | 9 forward |
| 7 s | Engine assists | 9 forward |
| 9 s | Separate rear-assist example | 9 forward and 13 on the rear harness |
| 12 s | Coast | 0 |
| 15 s | Regenerative braking | 9 returning to battery |
| 18 s | Regeneration and friction | 9 returning to battery |
| 21 s | Brakes hold at rest | 0 |

The rendered test checks the actual number of visible pulse meshes, pause and the 8% separation threshold. It exercises reset and calls the controller's focus-loss handler. The test uses controlled input and time. Physically switching windows on a second PC remains a manual check.

## Windowed launch

The initial Windows candidate passed offscreen checks but crashed once when opening directly in City Stop. Symbols for the failing executable placed the crash in the destruction of a procedural mesh scene proxy, while the renderer released a ray-tracing geometry handle on a worker thread. Fullscreen mode alone was never established as the cause.

The revised application selects the chassis once when entering the lesson and runs render graph setup inline with `r.RDG.ParallelSetup=0`. This avoids scheduling proxy deletion in parallel with other setup work. Hardware ray tracing remains enabled. The tradeoff is less parallelism in setup. Windowed defaults and the explicit **Windowed.cmd** launcher address display size independently.

The Windows launchers use the original 16, 32 and 48 pixel icon from Pearl Garage, copied from `public/icons/pearl.ico` to [Application.ico](../Build/Windows/Application.ico). The icon depicts the pearl-white RAV4 from the front.

## Packaged verification

The December 27, 2026 build produced two independent Windows archives. Both SHA-256 checks matched after creation. Each archive was extracted outside the source checkout to a directory containing spaces. Both passed the staged-asset check, all three process exits, 35 inspection screenshots, eight City Stop screenshots and the two live language captures. The lesson ran in Simplified Chinese on Development and English on Shipping. Both runs switched the film between English and Cantonese, including a paused switch. The checks verified the playback state and captions. They do not assess pronunciation.

| Build | ZIP bytes | Extracted bytes | First proof image | Next launch to first lesson image |
| --- | ---: | ---: | ---: | ---: |
| Development | 548,097,381 | 887,968,125 | 26.44 s | 7.09 s |
| Shipping | 468,251,085 | 666,118,147 | 14.57 s | 4.69 s |

These are times to the first saved image at 1920 x 1080, including warm-up. The Development trace was recorded while Shipping was building and another viewer was shutting down. Its short median game-thread samples were 58.66 ms assembled, 53.56 ms exploded and 25.52 ms for Hybrid system. The resolution, build type and concurrent workload differ from the baseline. A dedicated performance run is still needed.

Both the outer launcher and the game binary in each build matched the original icon at 32 pixels. The revised Development log confirmed inline setup and active ray tracing. Closing a visible City Stop window once exceeded a 24-second test timeout during concurrent verification. The process subsequently exited without creating another crash report.

The second visible launch directly into City Stop, after the other tests had finished, opened and closed cleanly in 7.21 seconds total, including a four-second observation interval. The two launches do not rule out an intermittent crash.

## Component inspector and Windows preview

The first inspector build exited during a rapid sequence of view changes after image 25. The updated build switches visibility on the procedural mesh section instead of recreating component scene proxies during filtering. Hardware ray tracing stays enabled.

For `v0.1.0-beta.1`, all 25 Node tests and seven Unreal tests passed. The 468,355,198-byte Shipping ZIP was extracted into a new folder with spaces in its name. All 30 files matched the staged files by SHA-256. The extracted build completed all 35 view captures, eight City Stop checkpoints, six part card captures and two live language captures. A second run completed the 35 view captures again. Those runs included the transition that previously failed. They cannot rule out an intermittent crash.

The part test exercises orbit, clicking a surface, clearing it from empty space, switching languages in place, hiding bodywork, separating the engine, changing views, selecting parts in City Stop and the accelerator cutaway, and closing the card. The automated mesh test checks depth ordering, section visibility, triangle misses and motion of the selection anchor.

## Remaining portability check

The [Windows guide](Windows.md) includes a test for a second machine. Only the development PC was available. An offline launch on a PC without Unreal, Visual Studio, Node or the checkout is still unverified.
