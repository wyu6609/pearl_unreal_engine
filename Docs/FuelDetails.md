# D-4S fuel delivery

The 2022 US RAV4 Hybrid SE uses the A25A-FXS engine. This view follows the Japan-built, non-plug-in vehicle. Each cylinder has a **port injector** at the intake runner and a **direct injector** in the head. The two rails operate at different pressures.

## Follow the fuel

1. The low-pressure line from the tank enters the engine bay. A branch feeds the existing port rail above the intake runners. The other branch feeds the mechanical high-pressure pump.
2. Camshaft No. 2 drives the pump through a roller lifter. A rigid pipe with two union nuts and a support connects the pump outlet to the direct injection rail.
3. The second rail sits below the intake ports. It carries the pressure sensor and supplies four direct injectors. The model separates each injector's body, holder, connector, seal, insulator and nozzle for inspection.

## Model interfaces

[`addFuelDetails`](../Tools/FuelDetails.mjs) builds the added parts in the `fuel` group. The port rail and its four injectors originate in [EngineDetails.mjs](../Tools/EngineDetails.mjs). The existing floor assembly supplies the tank line. Coordinates below are Pearl model millimetres with positive X aft, Y up and Z toward the driver.

| Interface | Model coordinates (X, Y, Z) |
|---|---|
| Tank line end | (-1168, 571, 350) |
| Low-pressure branch | (-1481, 928, 100) |
| Port rail union | (-1747, 835, 38) |
| Pump drive at the camshaft end | (-1529, 882, 72) |
| Direct rail centreline | (-1767, 741, -319) to (-1767, 741, 34) |
| Injector tips | X -1623, Y 773.1, Z -295, -195, -95 and 5 |

The locations, tube bends, casting profiles, bracket shapes and separation distances are reconstructed to fit the existing engine. The drive lobe and follower illustrate the mechanical connection. The tip and mounting features seat in the existing solid head without machined bores. The view omits internal pump valves, the electrical harness beyond the plugs, injector flow grades and some small retaining and backup rings. It does not simulate pressure, cam lift, metering, injection timing or spray.

## Evidence

- [RAV4 HV A25A-FXS high-pressure pump installation, 2021 to 2025](https://estimateca.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM100000001R19D.html?hashId=RM100000001R19D_01_0016&linkId=d3296e815) identifies the No. 2 cam, roller lifter, pump fasteners, pressure pipe and fuel tube connections.
- The repair illustrations show the [low-pressure feed connections](https://estimateca.mymitchell.com/t3Portal/document/rm/RM3510U/images/A405244.png) and [No. 1 fuel pipe with its support](https://estimateca.mymitchell.com/t3Portal/document/rm/RM3510U/images/A469542C01.png).
- [RAV4 HV direct injector installation](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM100000001R197.html?hashId=RM100000001R197_01_0002&linkId=d3235e987) and the [rail illustration](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/images/A403922N02.png) establish the head attachment, four rail bolts, pressure sensor, injector seals and retainers.
- [2022 RAV4 JPP fuel injection parts catalogue](https://www.toyotapartsdeal.com/parts-list/2022-toyota-rav4-jpp/engine_fuel_tool/fuel_injection_system.html) lists pump 23101-25040 and injector variants. The catalogue covers more than one build. The model makes no individual vehicle parts selection.
