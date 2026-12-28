# Toyota RAV4 5th Gen Hybrid

## Start on Windows

1. Extract the whole ZIP to a local folder. Keep `Pearl.exe`, `Engine` and `Pearl` together.
2. Run the top-level **Pearl.exe** inside **Windows**. The default window is 1280 x 720. If a previous install saved a fullscreen preference, double-click **Windowed.cmd** to open a window explicitly. Allow time for graphics initialization on first launch.
3. The assembled 2022 RAV4 Hybrid SE opens in English. Press **D**, then **Enter** to watch the 22-second city stop.

This build targets 64-bit Windows with DirectX 12 and Shader Model 6. If Windows reports a missing Visual C++ runtime, run the included `Engine\Extras\Redist\en-us\vc_redist.x64.exe` and try again. If the viewer reports missing files, extract a fresh complete copy. The car, captions and tour audio are included locally.

## Try a city stop

The demonstration assumes a warm vehicle with room in the traction battery to accept energy. The wheel and gear motion is slowed for visibility. Pedal percentages describe control travel. They do not report actual vehicle acceleration, brake pressure or battery charge.

| Control | What happens |
| --- | --- |
| Enter | Restart the replay from rest, including a short example of rear motor assistance. |
| Hold W or Up | Launch on electric power. Hold longer to increase input and bring in the engine. Release to coast. |
| Hold S or Down | Slow down. Green pulses indicate recovery. The amber bar shows the contribution of the disc brakes. Brake input takes priority. |
| Drag either pedal slider | Adjust demand directly. Release to lift off. Either pedal takes over from the replay. |
| Space / R | Pause or resume / return to rest with the controls released. |
| C | Replace the exposed drivetrain with the body or reveal the drivetrain again. |
| A / E | Assemble / separate the parts. Flow markers disappear at 8% separation. |
| D or Esc | Return to the assembled car. Esc dismisses an open part card first. Esc from the viewer closes the app. |

## Explore and listen

**Click a part on the car** to see its name and function. For example, choose **Engine**, press **C** to remove the covers, then click a piston. Press **Space** to pause moving parts. Drag the assembly slider to follow the selected part as the engine comes apart. Press **L** to switch the card between English and Simplified Chinese.

Click another surface to replace the card. Click empty space, the close button or press **Esc** to dismiss it. The marker hides when another surface blocks your view. Selecting a different view clears the card.

Drag to orbit and use the mouse wheel to zoom. Select a component to inspect it fully assembled. Use **C** for supported cutaways. Press **T** to play or stop the documentary, **S** during the film for subtitles and **L** for Simplified Chinese menus and captions with Cantonese narration. Press **L** again for English.

This is an educational reconstruction of the non-plug-in XA50. The scenario is illustrative. Its inputs and response are independent of Toyota calibration data.

## Check an extracted copy

For a portability test, use a Windows PC without the development tools or source checkout. With the PC offline, launch from a folder containing spaces. Confirm pearl paint, glass, lights, both wheel pairs and the battery are visible in their respective views. Try the replay, pause it and take over. Switch the film between English and Cantonese while playing and paused. Check that both scripts display correctly. Quit, reopen and confirm the initial assembled view. Record the GPU, OS, runtime installation, first launch time, repeat launch time and any missing assets.
