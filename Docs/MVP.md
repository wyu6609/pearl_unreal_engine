# Toyota RAV4 5th Gen Hybrid

## MVP release plan for the 2022 Hybrid SE AWD

**A first-time user should be able to explain where braking energy goes after three minutes with the model.** They open the pearl-white RAV4 on a Windows PC, drive a short stoplight demonstration, inspect a component and return to the moment that made them curious.

**First milestone.** Give a second person a Windows build of the existing viewer that runs offline without Unreal Editor. Then connect pedal input, vehicle motion and energy flow in one interactive scene.

This plan starts from [commit 992d1c4](https://github.com/wyu6609/pearl_unreal_engine/commit/992d1c44b5640b938dfae13a4273780d7a1772b4). All estimates, tickets and thresholds below are proposals. The target is a private Windows beta for owners, students and automotive enthusiasts. The browser preview stays available through the existing film link.

### What a successful first session looks like

| Elapsed time | User action | Visible result |
| --- | --- | --- |
| 0:00 to 0:20 | Open the app and choose **Try a city stop**. | The assembled vehicle transitions to a cutaway. The camera holds a stable three-quarter view of both axles and the battery. |
| 0:20 to 0:45 | Press the accelerator gently, then farther. | The front motor moves the car first. The engine joins as demand increases. A short label describes each change. |
| 0:45 to 1:15 | Release the accelerator, then press the brake. | Wheels keep rotating forward while slowing. Energy travels toward the battery. The disc brakes contribute near the stop. |
| 1:15 to 1:45 | Choose **Compare braking**. | Replay the same slowdown with friction alone and then with regeneration. Highlight heat at the discs and show the electrical return path. |
| 1:45 to 2:30 | Select the battery or front motor. | See its location, function and connections. Open the existing inspector at 0% separation, reveal its internals, then return. |
| 2:30 to 3:00 | Start again or open the recovery chapter. | See how stored energy can help with the next launch. The user can now explain what happened. |

The existing **Explore** and **Play documentary** paths stay accessible from the opening view. The session above is an example, with no timer or forced tutorial.

## Starting position at 992d1c4

| Already working | What still needs proof or implementation |
| --- | --- |
| Original Pearl preset, 24 inspection views, 35 proof captures, cutaways and separation controls | [Build.ps1](../Tools/Build.ps1) launches Unreal Editor in game mode. A standalone archive has yet to pass a clean-machine test. |
| Animated accelerator, rods, planetary gears, steering, brakes and energy pulses | [PearlViewer.cpp](../Source/Pearl/PearlViewer.cpp) advances crank and wheel angles at preset rates. [PearlScene.cpp](../Source/Pearl/PearlScene.cpp) cycles the brake separately. A pedal press currently demonstrates a component in isolation. |
| A 2:49 film with nine chapters, English and Cantonese narration and two subtitle tracks | The viewer needs chapter selection and a reliable return from inspection. Current background clicks and wheel input can stop the tour. |
| 1,540,683 triangles, 17,654 mesh ranges, 3,528 imported batches and 1,063 moving batches in the recorded build | These are rendering counts. [The model audit](XA50.md) documents dimensional differences and incomplete assemblies. The model has no verified OEM parts-completeness percentage. |
| 23 Node tests, four Unreal motion tests and a language-switch check | Add packaged-build tests, scenario assertions, performance measurements and first-time-user trials. |

### Preserve throughout

- U.S. 2022 XA50 Hybrid SE AWD, left-hand drive, non-plug-in. Keep the original paint, wheels and roof cap. Keep the black accessory spoiler and standalone headlamp and drive-mode controls out of the interface.
- Start fully assembled in English. Every explicit component selection, including a repeat selection, starts at 0% separation with covers on. Returning to a saved lesson or film restores that session.
- Keep Cantonese narration paired with Simplified Chinese menus, diagrams and subtitles. Switching language preserves time, pause state and the subtitle preference. Retain the existing English narration pace.
- Preserve the existing keyboard shortcuts and orbit, zoom and separation controls. Put new pedals and prompts only in the lesson. Never display a sign-in prompt or require a connection for local play.

## Delivery schedule

One experienced Unreal/C++ developer working full time, using the current assets and two available test PCs. Allow **21 to 30 engineering days**, roughly **5 to 7 calendar weeks** with pilot scheduling. This includes a small correction window. It excludes waiting for new measurements, hosting procurement and new voice production.

| Phase | Effort | Deliverable | Exit test |
| --- | ---: | --- | --- |
| 0. Prove distribution | 2 to 3 days | Standalone Windows package of the current viewer | A second PC opens the car, plays both languages and exits cleanly offline. |
| 1. Connect the systems | 5 to 7 days | One interactive stoplight sequence with the existing 3D assets | A recorded input sequence produces consistent motion, pedal positions, energy arrows and braking at 30 and 60 fps. |
| 2. Make the lesson discoverable | 4 to 5 days | Eight selectable locations, bilingual explanations and a braking comparison | Users can follow the power path in either direction and return from a component without losing their place. |
| 3. Connect the documentary | 3 to 4 days | Nine chapter jumps, inspect and resume, synchronized languages | Every chapter opens in both languages. Inspection and switching language preserve playback state. |
| 4. Verify quality and performance | 4 to 6 days | Reviewed model, legible UI, two graphics presets and measured requirements | The release candidate passes the device and content matrix below. |
| 5. Pilot and ship | 3 to 5 days | Ten observed sessions, fixes, versioned archive and release notes | Learning and reliability targets pass. The exact distributed archive passes the final smoke test. |

Schedule the pilot during phase 0. Capture the performance baseline then, and rerun it after each feature. Begin content review while the interaction work is underway.

### Who does what

| Responsibility | Commitment |
| --- | --- |
| Developer | Own the Win64 pipeline, scenario, interface, automation, profiling and bug fixes. Record first-run and steady-state results separately. |
| Product owner | Decide which people should receive the beta, approve the scope and review the final candidate. The developer can also fill this role. |
| Reviewers | Arrange one mechanical review of the five checkpoints and one Cantonese review of the narration, cards and captions. Capture corrections before the pilot. |
| Pilot participants | Schedule two groups of five, with a short session per person. At least one participant must try the download on a separate machine. |

Budget developer time first. The Windows beta can reuse the existing studio assets, voice tracks and preview. Any paid hosting, new models or measured scans need separate estimates. If interactive browser access becomes mandatory for launch, test it during phase 0 and re-estimate before committing to the Windows schedule.

## Implementation backlog

Ticket identifiers below are local planning references. Each checkbox represents a deliverable with a test. Complete each phase before depending on its output.

See the [verification record](Validation.md) for the tested hardware, standalone packaging checks, timings and remaining portability test.

### Phase 0 | Make the existing app portable

- [x] **01. Reproduce the baseline.** Create a clean source export at the pinned commit. Run the Node suite, Unreal motion tests, proof renders and live language check. Save tool versions, screenshots, loading times and frame traces for the assembled, exploded and hybrid views. The Windows build host already had Unreal installed.
- [x] **02. Package the Game target.** [Package.ps1](../Tools/Package.ps1) provisions the local Concept Car materials with the existing build script. Unreal Automation Tool builds, cooks, stages, packages and archives Win64 Development, then Shipping. Both use [Pearl.Target.cs](../Source/Pearl.Target.cs) and the [staging rules](../Config/DefaultGame.ini). Editor scripting stays on the builder.
- [ ] **03. Validate the archive.** [TestPackage.ps1](../Tools/TestPackage.ps1) checks the car manifest and binary, both WAVs and SRTs, map, paint, glass, lighting, energy-pulse mesh and fonts. Both ZIPs include the runtime installer, a quick start and packaged recovery instructions. **Open item** - repeat the [offline launch, language, quit and relaunch test](Windows.md) on a separate PC without Unreal, Visual Studio, Node or the checkout.

**Decision after day three.** If the standalone build fails, fix its first failing dependency before adding new assets. Keep the previous film available as the preview. Record the package size and the actual hardware used.

### Phase 1 | Connect driver input to the cutaway

- [x] **04. Define one scenario state.** The [lesson model](../Source/Pearl/PearlLesson.cpp) tracks pedal travel, time, wheel and crank angles, engine operation, MG2 power direction, rear assist, friction contribution and recovery availability. The HUD, scene and effects share its outputs. [PearlMotion.cpp](../Source/Pearl/PearlMotion.cpp) solves the linkage and gear constraints.
- [x] **05. Build the lesson scene.** Reuse the rolling chassis and add an inset for pedal travel. Show the battery, inverter, transaxle, front wheels and brakes together. Offer mouse sliders and keyboard equivalents. Brake input wins if both pedals are pressed. A replay button feeds the same model a saved input trace.
- [x] **06. Synchronize movement.** Advance the scenario at 120 Hz. Retain the visual slowdown that makes the machinery readable. Keep the engine stationary during the selected electric launch. Allow MG1 to rotate as the gear relationship requires. Connect regeneration to deceleration and available recovery. Suppress flow when stopped or when separation reaches 8%. Freeze state, labels and pulses on pause. Reset all angles and inputs consistently.
- [x] **07. Build the checkpoint tests below.** [Automation tests](../Source/Pearl/Tests/PearlLessonTests.cpp) compare snapshots at 30 and 60 fps and exercise reset, pause, repeated start, simultaneous pedals and input clearing. The rendered check also invokes the controller's focus-loss handler.

| Demonstration checkpoint | Mechanical motion | What the user should learn |
| --- | --- | --- |
| Ready, stationary | Wheels and engine still for this example. No moving pulses. | The vehicle can be ready with the engine stopped. |
| Gentle launch | Wheels turn forward, crank remains still. | Battery → inverter → MG2 → front wheels. |
| Stronger acceleration | Crank turns and the front motor assists. | Engine and electric power can work together. Rear assist appears only during a separately labeled example. |
| Braking while moving | Wheels slow without reversing. MG2 generates. | Wheels → MG2 → inverter → battery. Friction can contribute at the same time. |
| Limited recovery and stop | Friction contribution increases. Rotation and recovery cease at rest. | The vehicle still needs friction brakes. A subsequent launch can draw stored energy. |

Use a warm vehicle with available battery capacity as the scenario assumption. Label it **Illustrative example**. Avoid numeric calibration thresholds, invented charge percentages or claims that every RAV4 always behaves this way. A realistic-looking lesson does not establish real vehicle control logic.

### Phase 2 | Teach through inspection

- [ ] **08. Map eight selectable parts.** Use the traction battery, inverter, MG1, MG2, engine, power-split gearset, rear motor and front brake. Give each a stable ID, anchor, inspection view, bilingual name, function, connected part and source. Use projected markers or simple pick shapes. [PearlImport.cpp](../Source/Pearl/PearlImport.cpp) merges static geometry and disables collision, so avoid per-triangle picking across the whole vehicle.
- [ ] **09. Preserve context.** Select a marker to highlight its path and open a short explanation. Offer **Inspect**, **Follow connection** and **Back**. Save camera, lesson state and inputs before opening an inspector. Hide obscured markers and provide a keyboard-accessible list. Show no more than three labels at once. Confirm every path after orbit, zoom and reassembly.
- [ ] **10. Show why hybrid braking helps.** Compare two replays of the same speed trace. Highlight heat at the discs in the friction-only example, then show energy returning to the pack and any concurrent friction in the hybrid example. Label direction using arrows and text as well as color. Keep the existing fuel-economy comparison separate from this demonstration. No invented energy savings.

**Example component card**

> **MG2 · Front motor-generator**
>
> At launch, MG2 turns the front wheels. During braking, the wheels can turn MG2 to generate electricity. Follow the cable to the inverter to see where that electricity goes.
>
> **二号电机 MG2 · 前驱动电机**
>
> 起步时，MG2 带动前轮。减速时，车轮可以反过来带动 MG2 发电。沿着电缆找到逆变器，看看电能流向哪里。

### Phase 3 | Make the film interactive

- [ ] **11. Use one chapter timeline.** Use [the nine existing chapter boundaries](../Tools/Chapters.ffmeta) to generate a shared timing table with stable view IDs and localized titles. Validate all start times and the 169-second endpoint. Keep the current film edit, score and voice timing.
- [ ] **12. Add chapter selection and return.** Open a chapter by name or click the time bar. Save film time, language, subtitle state and playing/paused state on **Inspect this part**. Resume at the saved frame and corresponding PCM sample. Distinguish a click from an orbit drag. An accidental background click or scroll must never discard progress.
- [ ] **13. Verify bilingual playback.** Exercise each chapter in both languages, switch mid-sentence and while paused, and repeat ten switches. Target at most 250 ms of playback-position error after seek or resume, with no overlapping voices. Ensure the active caption matches the chosen language. Review Cantonese technical vocabulary with a fluent listener and flag the speaker change in the English closing comparison for editorial review.

### Phase 4 | Check the inside first, then the outside

- [ ] **14. Review interior and mechanical connections.** Follow pedal → controller, column → rack → tie rods, brake pedal → actuator → wheel, both fuel rails, heater pipes and the front/rear electrical paths. Inspect both sides at 0%, 25%, 50% and 100% separation. Fix visible gaps, clipping, reversed arrows and floating attachments that confuse the lesson.
- [ ] **15. Review the body and finish.** Check the assembled silhouette, glass, wheel arches, roof, panel seams, painted liftgate cap and parked wipers against reference angles. Preserve the verified 2,690 mm wheelbase and 1,600/1,619 mm track. [The current audit](XA50.md) records excess overall length, width and height of about 40, 63 and 54 mm. Check measurement conventions and accessories before changing local surfaces. Avoid scaling the entire vehicle.
- [ ] **16. Explain uncertainty.** Distinguish Toyota reference values, measurements of the model and illustrative internals. Link component notes from an in-app accuracy panel. Keep pressure, torque split, recovery percentage and control calibration out of numeric displays unless verified. Use a clear independent educational-model notice. A verified 1:1 claim requires measured surfaces, matching hardpoints and a defined tolerance review.
- [ ] **17. Profile and tune.** Record game thread, render thread, GPU, frame times and peak memory on both PCs. Use the existing studio appearance for High. For Balanced, test resolution scaling, reflection quality and shadow cost one change at a time. If CPU-limited, measure transform updates and visibility changes before reducing geometry. Preserve material separation and readable wires, joints and labels.
- [ ] **18. Run the matrix.** Exercise the packaged viewer, the film and the visual comparisons below. Keep a screenshot and short failure description for every blocking issue. Retest on the exact candidate build.

### Proposed release tests

| Area | Protocol | Pass condition |
| --- | --- | --- |
| Fresh machine | Windows 11 x64, DX12/SM6, SSD, offline after prerequisites. Three launches per machine. | Three successful launches on each PC. Target a usable assembled view within 30 seconds on the slower PC. Record first launch separately. |
| Performance | Current RTX 5080 machine and a second, lower-spec PC, ideally RTX 3060 12 GB class. Replay a 90-second route three times after warm-up at 1080p. | Proposed p95 frame time at most 18 ms on High on the first machine and 33.3 ms on Balanced on the second. No recurring stall over 100 ms. Report actual specs and results. |
| Interaction | All 24 views, repeat selection, assembly, cutaway, pedal drag, pause, back, replay, keyboard and mouse. | No wrong selection, hidden required control, stuck input or stale overlay. Component selection always resets separation to 0%. |
| Layout | 1280×720, 1920×1080, 3440×1440, both languages, 100% and 150% desktop scaling. | No clipping, missing glyphs or overlapping prompts. All essential actions reachable without shortcuts. |
| Content | Full film, all chapter jumps, eight markers, five scenario checkpoints and braking comparison. | All states match their explanations. No misleading direction, missing recovery pulses, contradictory caption or unmarked speculative measurement. |
| Stability | 30-minute mixed session, ten lesson resets, three full film plays and repeated view changes. | No crash, silent track loss, persistent input lock or repeated memory growth across identical loops. |

Measure performance in a packaged Development build with profiling enabled. Confirm behavior again in Shipping. These targets are provisional until measured. Keep the actual tested hardware list in the release notes.

### Phase 5 | Pilot, publish and support

- [ ] **19. Run a small observed pilot.** Recruit five English speakers and five Cantonese speakers who read Simplified Chinese. Start from the extracted package. Give each person the prompt below without explaining the controls. Record task time, first wrong turn and any request for help. Use session notes without collecting vehicle identifiers.

> Show me where the energy goes when this car slows down. Find the battery, show how that energy can help the next start, and explain when the disc brakes help.

**Learning gate.** At least four of five people in each language complete all three tasks unaided within three minutes of reaching the car. A successful explanation identifies the battery, connects wheel-driven generation to reuse at launch, and gives one valid friction-brake condition. This is a usability signal from a small sample. If either group misses the target, improve the specific failed step and retest with fresh users.

- [ ] **20. Triage and fix.** Block release on crashes, failed offline launches, missing core content, wrong mechanical relationships, wrong energy direction, inaccessible critical controls or a broken supported language. Track cosmetic defects separately with a screenshot, owner and expected fix.
- [ ] **21. Prepare a release candidate.** Create a versioned Windows ZIP, checksum, one-page start guide, tested hardware table, known limits, credits and source commit. Review asset and narration distribution permissions before broader sharing. Keep raw development assets and personal data out of the archive. Verify access from a tester account. A private repository link only works for people with access.
- [ ] **22. Deliver and monitor.** Share the approved release through a controlled download. Keep the original Google Drive preview labeled separately from the bilingual film. List the executable, controls and language options first. Collect OS, GPU, build version, action and expected/actual outcome with each report. Retain the previous tested ZIP and restore its link if a release blocker appears. For a first beta, withdraw a broken download and keep the film available.

## Verification workflow

The current repository already supports these checks on a configured development machine. Run from the repository root.

```powershell
node --test Tools/*.test.mjs
.\Tools\Test.ps1
.\Tools\Render.ps1 -Proof -SkipBuild
.\Tools\Render.ps1 -TourCheck -SkipBuild
.\Tools\Render.ps1 -TourCheck -SkipBuild -Cantonese
```

Run [TestPackage.ps1](../Tools/TestPackage.ps1) with `-Lesson` or `-CantoneseLesson` to exercise the packaged app. The live language test requires an audio device. Inspect the screenshots for both drive and recovery pulses. The studio checks the pulse mesh and material at startup. Chapter navigation tests belong to phase 3.

Run the Node suite on each proposed merge. Run motion and render checks on a configured Unreal machine before tagging a candidate. Save build logs, a baseline comparison, the device matrix and pilot outcomes alongside the release record. Re-render the GIF and bilingual film when their visuals, story or timing change.

## Scope and decisions after the pilot

| If this happens | Next decision |
| --- | --- |
| The schedule slips | Keep packaging, the stoplight sequence, comparison, bilingual controls, inspections and release tests. Cut free scrubbing first, retain chapter jumps, then reduce eight markers to the battery, inverter, MG2 and front brakes. Record the scope change before testing. |
| Interested users cannot install a Windows build | Pilot Unreal Pixel Streaming with one GPU-backed session and a browser client. Measure latency, connection failures, cost per completed session and viewer isolation before expanding. Keep a video fallback. |
| Users can operate the viewer but cannot explain braking | Simplify the comparison and labels. Retest comprehension before adding new parts. |
| Users want deeper inspection | First close the cabin HVAC housing, blower and duct gaps. Next trace EGR, refrigerant, DC-to-DC and remaining harness paths. Then revisit body surfaces with measured references. |
| Verified 1:1 geometry becomes a requirement | Start a separate metrology milestone with a matched scan or licensed dimensional data, datum alignment, tolerances and a per-assembly deviation report. |

Defer other vehicles, plug-in variants, open-road driving, full Toyota control simulation, accounts, multiplayer and native mobile builds. The MVP is complete when a new user can get the app, understand one hybrid event, inspect the participating parts and successfully return to the lesson.

## Reference material

- [Toyota's 2022 RAV4 Hybrid overview](https://pressroom.toyota.com/vehicle/2022-toyota-rav4-hybrid/) and the [2022 owner's manual, hybrid operation, pp. 72 to 75](https://www.carmanualsonline.info/toyota-rav4-hybrid-2022-owners-manual/8).
- [Model-specific assembly audit](XA50.md), [hybrid power flow](Hybrid.md), [accelerator](Accelerator.md), [D-4S delivery](FuelDetails.md) and [coolant circuits](EngineCoolant.md).
- Epic's [build and packaging workflow](https://dev.epicgames.com/documentation/en-us/unreal-engine/build-operations-cooking-packaging-deploying-and-running-projects-in-unreal-engine), [profiling overview](https://dev.epicgames.com/documentation/unreal-engine/introduction-to-performance-profiling-and-configuration-in-unreal-engine) and [Pixel Streaming overview](https://dev.epicgames.com/documentation/unreal-engine/overview-of-pixel-streaming-in-unreal-engine).
