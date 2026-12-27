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
| Front and rear traction motors | 88 kW front, 40 kW rear |
| Complete hybrid system | 219 net hp. The individual peak ratings cannot be added together. |
| Lithium-ion pack | 70 cells for model code AXAL54L. The cutaway groups them into two rows of 35. |

Toyota's U.S. brochure lists 259 V for the lithium-ion Hybrid SE. The owner's manual lists 252 V nominal for AXAL54L. The model therefore identifies the pack by chemistry and cell count. Some trims and the plug-in RAV4 Prime use different packs.

## Reading the animation

The cutaways slow the motion to make the mechanisms legible. Compare the two outer pistons with the inner pair, then follow the crankshaft into the transaxle. The three scenes illustrate possible operating conditions. The car's controller continuously adjusts engine speed, rear assistance and regeneration.

Pearl Garage supplies the [engine and transaxle](https://github.com/wyu6609/pearl-garage/blob/9082d7e3a9ee66c4d6d35e8b98d2ea5654bc35f9/src/model/engineInternals.js) and [battery and rear drive](https://github.com/wyu6609/pearl-garage/blob/9082d7e3a9ee66c4d6d35e8b98d2ea5654bc35f9/src/model/hybridLayout.js). The model uses illustrative castings, cell labels and separation paths. The animation does not predict road performance, electrical loads or safe disassembly order.

## Toyota references

- [2022 U.S. RAV4 brochure, pp. 11 and 24](https://www.toyota.com/content/dam/toyota/brochures/pdf/2022/rav4_ebrochure.pdf#page=24) covers SE equipment, motor ratings and battery variants.
- [2022 RAV4 Hybrid owner's manual, OM0R058U](https://www.toyota.com/owners/warranty-owners-manuals/vehicle/rav4-hv/2022) explains hybrid operation on pp. 72-75 and lists engine, motor and battery specifications on pp. 667-668.
- [Toyota's RAV4 technology overview](https://pressroom.toyota.com/rav4-technology-smartest-suv-on-the-block/) describes the fifth-generation transaxle and battery location. The launch model used a different battery chemistry.
- [Toyota's 2022 model announcement](https://pressroom.toyota.com/toyota-celebrates-25-years-of-the-rav4-in-north-america-introduces-new-se-hybrid-grade-for-2022/) describes the independent rear motor and proactive AWD.
- [Toyota's explanation of power splitting](https://global.toyota/en/detail/20209700) covers the planetary gearset, generator and bidirectional power conversion.
