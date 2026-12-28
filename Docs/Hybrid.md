# Toyota RAV4 5th Gen Hybrid

## How the XA50 hybrid system works

The U.S. **2022 RAV4 Hybrid SE** has two paths to the front wheels and a separate electric drive at the rear. Start at the front transaxle. The planetary gearset splits engine power between the wheels and a motor-generator called **MG1**. A second motor-generator, **MG2**, drives the front wheels through reduction gears. Their coordinated speeds give the eCVT its continuously variable ratio.

## Three moments in a drive

| Scene | What to watch |
| --- | --- |
| Electric drive | The crankshaft rests while the traction battery supplies the inverter. The inverter converts DC to AC for MG2. The planetary gears can still turn with the engine stopped. |
| Hybrid acceleration | The crankshaft turns the planet carrier. MG1 can generate electricity while engine torque reaches the front axle mechanically. MG2 adds torque, drawing electrical power from MG1, the battery or both. |
| Regenerative braking | The wheels drive the traction motor as a generator. The rotor keeps turning forward while the braking torque opposes motion. Power flows back through the inverter to the battery. Friction brakes supply additional stopping force as needed. |

**Follow the orange cables.** The battery sits beneath the rear bench. The rear drive has its own motor and reduction gears. It can add torque on demand, even before wheel slip. There is no propeller shaft connecting the front transaxle to the rear axle.

## Matching the SE

| Component | Reference value |
| --- | --- |
| A25A-FXS inline four | 2,487 cm³, 87.50 mm bore, 103.48 mm stroke, 176 hp |
| Front and rear traction motors | 88 kW and 202 N·m front, 40 kW and 121 N·m rear |
| Complete hybrid system | 219 net hp. The individual peak ratings cannot be added together. |
| Lithium-ion pack | 70 cells for model code AXAL54L. The cutaway groups them into two illustrative rows of 35. |
| Chassis | 105.9 in wheelbase, 63.0 in front track, 63.7 in rear track. The steering ratio is 14.3 to 1. |

Toyota's U.S. brochure lists 259 V for the lithium-ion Hybrid SE. The simulation follows the AXAL54L column of the owner's manual on p. 668. Multiplying 70 cells by 3.6 V gives 252 V nominal. Multiplying by 3.7 Ah gives 0.9324 kWh nominal. Only a portion is usable. The AXAH54L nickel-metal hydride variant and plug-in Prime have different packs. The simulation assumes the lithium-ion configuration without verifying an individual vehicle's certification label.

The lesson uses a rounded curb mass of 1,715 kg. The Hybrid SE column on p. 26 of the brochure lists 3,780 lb with an inconsistent FWD suffix. [Edmunds lists 3,780 lb for the AWD Hybrid SE](https://www.edmunds.com/toyota/rav4-hybrid/2022/st-401922819/features-specs/). Payload, tire deflection and individual options will change real-world results.

## From wheel speed to motor speed

The [P710 front transaxle](https://jdmfsm.info/Auto/Japan/Toyota/RAV4/XA40%20RAV4%20%282012-2018%29/2017%20RAV4%20and%20Hybrid%20AXAA52%20AXAA54%20AXAH52%20AXAH54%20AXAL52%20AXAL54%20Service%20Manual%20USA%20%28N00343%29/N00343/manual/ncf/contents/NM100000001ETYH.html) has a 30-tooth sun, 23-tooth planet pinions and a 78-tooth ring. The engine turns the carrier. The sun connects to MG1. The ring shares the output gear. The [Q610 rear drive](https://jdmfsm.info/Auto/Japan/Toyota/RAV4/XA40%20RAV4%20%282012-2018%29/2017%20RAV4%20and%20Hybrid%20AXAA52%20AXAA54%20AXAH52%20AXAH54%20AXAL52%20AXAL54%20Service%20Manual%20USA%20%28N00343%29/N00343/manual/ncf/contents/NM100000001H3TU.html) uses a separate motor and two reduction stages. Both links point to mirrors of Toyota service publication NM3620E. These are unit-level references for the XA50 family. The animation assumes straight-line motion and equal wheel speeds for the drivetrain cutaway.

| Shaft | Revolutions per wheel revolution | Derivation from the tooth counts |
| --- | ---: | --- |
| Front ring | 3.60566 | (49 / 53) × (78 / 20) |
| MG2 | 11.94375 | (49 / 16) × (78 / 20) |
| Rear motor | 10.78148 | (41 / 15) × (71 / 18) |

The [2022 U.S. brochure, p. 25](https://www.toyota.com/content/dam/toyota/brochures/pdf/2022/rav4_ebrochure.pdf#page=25), prints 3.605 and 10.781 for the Hybrid SE. The simulation retains the full tooth-count fractions.

For signed speeds in rpm, `30 × MG1 + 78 × ring = 108 × engine`. With the engine stopped, the sun turns backward at 2.6 times the ring speed. A spinning motor can carry zero torque. Rear assistance therefore depends on requested torque and available electrical power. The display uses one slow-motion factor of 1/72 for wheel and crank angles, preserving these ratios.

## Replaying the city stop

The 22-second lesson samples pedal inputs at 120 Hz. The manual controls and replay use the same [hybrid model](HybridModel.md). It computes axle torque, battery power, state of charge and blended braking. The lesson divides net axle torque in N·m by a 0.364 m tire radius to obtain force in newtons. That radius approximates the unloaded 225/60R18 tire. The model then subtracts estimated rolling resistance and aerodynamic drag and divides by vehicle mass. It integrates speed in m/s on level pavement. The [lesson source](../Source/Pearl/PearlLesson.cpp) contains the pedal keyframes and integration steps.

For manual driving in the lesson, the accelerator request tapers between 90 and 100 km/h until the road load balances drive force. This keeps the car within the meter range. Toyota's production speed limiter and the vehicle's maximum speed are outside the scope of the model.

| Replay time | Expected behavior |
| --- | --- |
| 4 s | MG2 drives the car. MG1 turns backward with the crankshaft stationary. |
| 7 s and 9 s | The engine joins first. Stronger demand brings in the rear motor. |
| 12 s | The lesson shows a zero-drive-torque glide. Road resistance slows the wheels. |
| 15 s | The front motor absorbs power, the battery receives charge and the wheels continue forward. |
| 18 s and 21 s | Friction fills the brake demand that recovery cannot meet. At rest, the pads hold the car without further energy recovery. |

Positive battery power in kW means discharge. A negative value means charge. The moving dots follow that sign, and their rate scales with the square root of power for readability. The rear cable uses its own motor power. The cutaway hides cable pulses once the parts separate. The lesson accumulates recovered battery energy and friction heat separately in Wh. The energy estimates omit thermal dynamics and vehicle-specific controller maps.

## Reading the animation

Compare the two outer pistons with the inner pair, then follow the crankshaft into the transaxle. Isolated documentary scenes use a virtual test stand to hold example speeds of 28 km/h for electric drive or recovery and 42 km/h for combined drive. An external load balances the wheel torque. The examples begin each step at 60% charge so a looping exhibit can sustain a single condition. Charge evolves throughout the city lesson.

The pump and fan animations use normalized engine, inverter and battery loads plus road speed as visual cues. Measured temperatures, cooling maps and fan speeds were unavailable. Camera cuts, component separation and instructional graphics still follow the film's narration.

The standalone steering cutaway uses a small handwheel sweep. Column joints, rack travel, tie rods and wheel angle follow that input. Toyota lists sport-tuned MacPherson front struts, independent multi-link rear suspension and electronically coordinated braking for this trim. [Suspension details](Suspension.md) describe the inspection geometry.

Pearl Garage supplies the [engine and transaxle](https://github.com/wyu6609/pearl-garage/blob/9082d7e3a9ee66c4d6d35e8b98d2ea5654bc35f9/src/model/engineInternals.js) and [battery and rear drive](https://github.com/wyu6609/pearl-garage/blob/9082d7e3a9ee66c4d6d35e8b98d2ea5654bc35f9/src/model/hybridLayout.js). The model uses illustrative castings, cell labels and separation paths. The animation does not predict road performance, electrical loads or safe disassembly order.

## Toyota references

- [2022 U.S. RAV4 brochure, pp. 11 and 24-26](https://www.toyota.com/content/dam/toyota/brochures/pdf/2022/rav4_ebrochure.pdf#page=24) covers SE equipment, motor ratings, battery variants, steering and dimensions.
- [2022 RAV4 Hybrid owner's manual, OM0R058U](https://www.toyota.com/owners/warranty-owners-manuals/vehicle/rav4-hv/2022) explains hybrid operation on pp. 72-75. The manual mirror shows [engine measurements on p. 667](https://www.manuals.co.uk/toyota/rav4-hybrid-2022/manual?p=667) and [motor and battery specifications on p. 668](https://www.manuals.co.uk/toyota/rav4-hybrid-2022/manual?p=668).
- [Toyota's RAV4 technology overview](https://pressroom.toyota.com/rav4-technology-smartest-suv-on-the-block/) describes the fifth-generation transaxle and battery location. The launch model used a different battery chemistry.
- [Toyota's 2022 model announcement](https://pressroom.toyota.com/toyota-celebrates-25-years-of-the-rav4-in-north-america-introduces-new-se-hybrid-grade-for-2022/) describes the independent rear motor and proactive AWD.
- [Toyota's explanation of power splitting](https://global.toyota/en/detail/20209700) covers the planetary gearset, generator and bidirectional power conversion.
- [Weber State University, Understanding the Toyota RAV4 Hybrid](https://www.youtube.com/watch?v=O61WihMRdjM) shows the P710 front transaxle and Q610 rear drive on the bench.
