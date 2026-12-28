# RAV4 Hybrid SE | Electronic accelerator

The **2022 U.S. RAV4 Hybrid SE AWD** uses a floor-hinged accelerator. Pressing it requests drive force. The hybrid vehicle control ECU decides how much work the engine and motors should do. At low demand, the vehicle can accelerate with the engine stopped.

## Follow the motion

1. **Pedal.** The long ribbed tread pivots at the heel, to the right of the brake. A locating claw and two bolts secure the base. The small piece Toyota calls the pedal pad clips over the base with four claws. See the [floor mount](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/images/A431896C01.png) and [pad detail](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/images/A431892.png).
2. **Sensor.** A bent rod behind the tread moves the magnetic rotor in a separate housing above the pedal. Three nuts hold the housing stationary. A single plug enters from above. The [installed assembly](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/images/A431889.png) and [installation procedure](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM100000001FHA2.html?hashId=RM100000001FHA2_01_0008&linkId=d10798e2510) show the mechanical interface.
3. **Controller.** The six wires lead to the hybrid vehicle control ECU behind the driver's instrument cluster, near the steering column. Look for a vertical module with three stacked connectors. See [location 13](https://estimateca.mymitchell.com/t3Portal/document/rm/RM3510U/images/E395079C02.png), [brackets](https://toyotaepc.com/diagrams/US_A1/84J529.webp) and [2022 ECU removal](https://estimateca.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM1000000021ZTX.html?hashId=RM1000000021ZTX&linkId=d2206e1446).

## How the request reaches the wheels

Two non-contact Hall elements sense rotation. **VPA** measures demand. **VPA2** provides a second reading so the controller can detect disagreement. Both voltages rise as the pedal moves. The controller considers driving conditions and battery limits before requesting engine power and motor torque.

```mermaid
flowchart TD
    A[Heel pivot and bent rod] --> B[Dual Hall sensor]
    B -->|VPA| C[Hybrid vehicle control ECU]
    B -->|VPA2| C
    C -->|Power and speed| D[Engine control module]
    C -->|Torque requests| E[Motor control and inverters]
    D --> F[Engine throttle and fuel]
    E --> G[Front MG1 and MG2]
    E --> H[Rear motor on demand]
```

The arrows show information flow. Toyota's [2022 lithium-ion hybrid data list](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM1000000020SY9.html?hashId=RM1000000020SY9&linkId=d8036e29625) distinguishes the two pedal readings, target engine output and requested front and rear motor torques. See [Hybrid.md](Hybrid.md) for mechanical and electrical power flow.

## Six-wire sensor connection

The [A65 harness face](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/images/A380541C46.png) shows pins 1 through 6 in a single row with the latch up. The [wiring diagram](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/images/A299132E64.png) and [ECU terminal table](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM100000001OBCB.html?hashId=RM100000001OBCB&linkId=d8025e6307) identify the two supply, return and signal paths.

| Sensor plug | Hybrid ECU | Terminal | Wire | Function |
| --- | --- | --- | --- | --- |
| A65-1 | A29-26 | VCP2 | Sky blue | Check channel 5 V supply |
| A65-2 | A29-25 | EPA2 | Pink | Check channel return |
| A65-3 | A29-38 | VPA2 | Gray | Check signal |
| A65-4 | A29-24 | VCPA | Red | Main channel 5 V supply |
| A65-5 | A29-37 | EPA | Blue | Main channel return |
| A65-6 | A29-36 | VPA | Green | Main position signal |

The [Hall sensor graph](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/images/A222964E81.png) marks **VPA at 0.80 to 3.188 V** and **VPA2 at 1.60 to 3.988 V** from release to full depression. Use those markers as animation guides. The graph extends beyond the full-depression marker. Toyota's [sensor diagnostics](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM100000001OBBB.html?hashId=RM100000001OBBB&linkId=d2340e4533) specify wider acceptable ranges.

## Japan-built parts references

For the left-hand-drive AXAL54L lithium-ion hybrid, see the [JPP exploded view](https://toyotaepc.com/diagrams/US_A1/781622.webp), [accelerator catalog](https://toyotaepc.com/toyota/rav4-jpp/US/accelerator-link), [hybrid ECU catalog](https://toyotaepc.com/toyota/rav4-jpp/US/hev-control-computer) and [SE fitment](https://parts.longotoyota.com/oem-parts/toyota-control-module-8998042671).

| Callout | Component | Production reference |
| --- | --- | --- |
| 78010F | Accelerator pedal | 78101-33061 from December 2021, replacing 78101-33060 |
| 78110K | Rod and sensor | 78110-33131 from November 2020 |
| 78118 | Base pad | 78117-33020 |
| 89981 | Hybrid control computer | 89980-42670 through March 2022, 89980-42671 from April 2022 for this model year |

**Reconstruction limits.** The exact build month and installed revisions remain unverified. The model's dimensions, pedal stroke, interior geometry, sensor internals, harness routing and animated signals are illustrative. Toyota's drawings establish the layout and circuit relationships. The animation does not reproduce factory calibration or live telemetry.
