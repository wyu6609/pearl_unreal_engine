# 2022 RAV4 Hybrid SE | Engine cooling

The **A25A-FXS** uses an electric pump to move coolant through the gasoline engine. The engine control module varies pump speed with coolant temperature, engine speed and road speed. The inverter has its own pump, cooler and hoses.

## Follow the coolant

| At the engine | What to look for in the model |
| --- | --- |
| Lower radiator hose | Coolant returning from the radiator reaches the inlet thermostat. The two-bolt housing separates to expose the seal, spring and valve. Toyota specifies initial opening at 80 to 84 °C and at least 8 mm of lift at 95 °C. |
| Water pump | The impeller feeds the block through the cast discharge neck. Four bolts retain the housing. The six-contact C23 plug carries power, grounds, the speed command and feedback. Pump speed can vary independently of crankshaft speed. |
| Upper radiator hose | A three-bolt outlet at the head connects to the radiator. A smaller branch runs below the intake. |
| Heater branch | The bypass outlet feeds the heater inlet through a hose containing an electrically controlled shutoff valve. The cabin core transfers heat from engine coolant to the air. The return line connects to a separate No. 2 pipe. |

Toyota's [pump removal drawings](https://estimateca.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM100000001R5PP.html?hashId=RM100000001R5PP&linkId=d1496e2038), [pump control description](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM100000001QEYO.html?hashId=RM100000001QEYO) and [C23 wiring diagram](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/images/A409168E11.png) identify the engine pump. The [thermostat installation](https://estimateca.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM1000000021U3Y.html?hashId=RM1000000021U3Y_01_0004&linkId=d3244e6001) and [inspection](https://estimateca.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM1000000021U3X.html?hashId=RM1000000021U3X&linkId=d1378e2496) identify the No. 7 hose connection and valve limits.

## Japan-built hybrid references

Use **AXAL54, A25A-FXS** in the [JPP catalog](https://toyotaepc.com/toyota/rav4-jpp/US/radiator-water-outlet?model_dir=662450). The December 2021 onward drawings are **168055C** for the engine and **168104D** for the radiator. The [2022 parts listing](https://www.toyotapartsdeal.com/parts-list/2022-toyota-rav4-jpp/engine_fuel_tool/radiator_water_outlet.html) identifies these reference families.

| Component | Catalog reference |
| --- | --- |
| Water inlet housing and electric pump | 16032-25010 |
| Water inlet with thermostat | 16031 family |
| No. 7 bypass hose | 16295-25010 |
| Radiator outlet fitting on cylinder head | 16331-25030 |
| Water bypass outlet | 16305-25030 |
| Hybrid bypass hose with flow-shutting valve | 16260-25021 |
| Heater return pipe subassembly | 16207-25010 |
| Heater inlet and outlet hoses | 87209-42290 and 87209-42300 |
| Heater radiator unit | 87107-33130 |

The [2022 valve procedure](https://estimateca.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM1000000021U3Z.html?hashId=RM1000000021U3Z&linkId=d1492e1174) distinguishes the heater inlet and return. Compare the [installed valve and hose](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/images/A439779C01.png) with [engine installation steps 23 to 24 and 34 to 35](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM1000000021JWC.html?hashId=RM1000000021JWC_01_0103&linkId=d3190e1099).

## Behind the dashboard

From the two engine-side quick connectors, follow the inlet and return hoses to the dash panel. Each hose overlaps a rigid pipe under a spring clip. The pipes pass through two shared grommets and a retainer, then bend around the driver's edge of the heater core. The exploded view keeps both crimped pipes with the core and separates the seals and clamp. The fin pack sits between the two headers behind the center of the dashboard.

The [JPP heater piping drawing 87H466A](https://toyotaepc.com/diagrams/US_A1/87H466A.webp) and [hose catalog](https://toyotaepc.com/toyota/rav4-jpp/US/heating-air-conditioning-water-piping) identify both hose connections. Toyota's [A25A-FXS HVAC disassembly](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM100000001QMYQ.html?hashId=RM100000001QMYQ_01_0063&linkId=d10809e222) shows the [pipe clamp](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/images/E414958.png) and [heater core with both pipes](https://estimate.mymitchell.com/t3Portal/document/rm/RM3510U/images/E407618C01.png). The [2022 JPP cooler unit catalog](https://www.toyotapartsdeal.com/parts-list/2022-toyota-rav4-jpp/electrical/heating_air_conditioning_cooler_unit.html) lists the heater radiator under 87107A.

## Reconstruction limits

[EngineCoolant.mjs](../Tools/EngineCoolant.mjs) joins both existing [radiator hoses](../Tools/EngineDetails.mjs) in the cooling group. Dimensions, casting shapes, passages, blade count, winding layout, hose bends, wiring detail and separation distances are illustrative. The exploded pump shows internal functions within a service assembly. Animated rotation illustrates operation without simulating coolant flow, valve timing or measured pump speed.

The cabin core fits the space between Pearl's bulkhead and dashboard. Its size, tube spacing, fin count and staggered pipe positions follow the model's available space and existing hose ends. Production dimensions and clearances remain unverified. The surrounding HVAC case, blower and ducts are outside this assembly. The small engine pipes stop at the intake mounting points. This view omits downstream EGR and throttle connections and a complete electrical harness. The catalog references identify component families. Exact installed revisions remain unverified.
