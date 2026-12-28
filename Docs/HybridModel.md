# 2022 RAV4 Hybrid SE driving model

The lesson and the documentary share [FPearlHybrid](../Source/Pearl/PearlHybrid.cpp). It estimates shaft speeds, machine torques, battery energy and wheel commands for a U.S. XA50 non-plug-in hybrid. Treat the output as an engineering illustration. No Toyota ECU code, calibration maps, vehicle telemetry or VIN-specific measurements were available.

## Published inputs

| Input | Value used | Evidence and scope |
| --- | --- | --- |
| Engine and system | A25A-FXS family, 2,487 cc, 176 hp (131.2 kW), 163 lb-ft (221 Nm), 219 hp combined (163.3 kW) | Toyota [2022 Hybrid information](https://pressroom.toyota.com/vehicle/2022-toyota-rav4-hybrid/), [product sheet mirror](https://device.report/m/96200f26a44ad4ac643907758e4977770af23750cdb399e497b82a5e8a85e7df), [Toyota technical preview](https://www.toyotapartsandservice.com/collision_pros_pub/2019-rav4-new-model-technical-preview) |
| Electric traction | Front MG2 88 kW, 202 Nm. Rear MGR 40 kW, 121 Nm | Toyota [2022 HEV owner's manual OM0R058U, p. 668](https://www.carmanualsonline.info/toyota-rav4-hybrid-2022-owners-manual/10/?srch=battery), [Toyota manual lookup](https://www.toyota.com/owners/warranty-owners-manuals/vehicle/rav4-hv/2022/) |
| Battery example | AXAL54L lithium-ion, 70 × 3.6 V, 3.7 Ah. Nominal 252 V × 3.7 Ah = 932.4 Wh | Manual p. 668. AXAH54L uses a different nickel-metal hydride pack. The app models one configuration. |
| Wheels and geometry | 225/60R18, nominal radius 0.3636 m rounded to 0.364 m. Wheelbase 105.9 in, tracks 63.0 / 63.7 in. Rig uses 2.690 m and 1.600 / 1.619 m | Toyota [2022 U.S. brochure, specifications](https://www.toyota.com/content/dam/toyota/brochures/pdf/2022/rav4_ebrochure.pdf#page=24) and product sheet |
| Mass | 3,780 lb, rounded to 1,715 kg, no added payload | Brochure Hybrid SE column and [Edmunds SE listing](https://www.edmunds.com/toyota/rav4-hybrid/2022/st-401922819/features-specs/) |
| Steering and suspension | Electric rack and pinion, 14.3:1, 2.76 turns lock to lock. Front MacPherson struts and rear multi-link, stabilizers at both ends | U.S. brochure, Hybrid SE. |

Toyota publications disagree on some details. The brochure gives 259 V, so this model uses the more specific cell count and nominal voltage in the 2022 manual. The product sheet gives 5,700 rpm at peak engine power against 5,300 rpm in the brochure. The model uses 5,700 rpm as a simulation ceiling. The product sheet lists 3,755 lb for the SE and the brochure includes an inconsistent FWD suffix. The selected mass is a reference estimate. Confirm the actual model code, battery and curb weight separately before using a particular vehicle as a benchmark.

## Shafts and power

The [P710](https://jdmfsm.info/Auto/Japan/Toyota/RAV4/XA40%20RAV4%20%282012-2018%29/2017%20RAV4%20and%20Hybrid%20AXAA52%20AXAA54%20AXAH52%20AXAH54%20AXAL52%20AXAL54%20Service%20Manual%20USA%20%28N00343%29/N00343/manual/ncf/contents/NM100000001ETYH.html) and [Q610](https://jdmfsm.info/Auto/Japan/Toyota/RAV4/XA40%20RAV4%20%282012-2018%29/2017%20RAV4%20and%20Hybrid%20AXAA52%20AXAA54%20AXAH52%20AXAH54%20AXAL52%20AXAL54%20Service%20Manual%20USA%20%28N00343%29/N00343/manual/ncf/contents/NM100000001H3TU.html) tooth counts come from mirrored Toyota New Car Features tables for the XA50 family. The application assumes those reductions carry over to this 2022 configuration. See [Hybrid animations](Hybrid.md) for the visual mapping.

- Signed wheel angular speed in rad/s equals longitudinal speed in km/h divided by 3.6 and by tire radius in metres. Road and crank phases integrate rad/s over seconds.
- Multiply wheel rpm by (49/53)(78/20) for the ring, (49/16)(78/20) for MG2 and (41/15)(71/18) for the electrically independent rear drive. Shaft estimates assume rolling without slip.
- In the ideal planetary, 30 × MG1 rpm + 78 × ring rpm = 108 × engine rpm. MG1 reaction torque equals -30/108 of engine torque. The ring receives 78/108 before reduction. With the carrier stopped, MG1 can spin backwards without generating.
- Mechanical kW equals Nm × rpm × 2π / 60,000. Negative machine kW indicates generation. MG1 can feed the two traction inverters directly. Only the residual electrical load changes battery state of charge (SOC).
- Positive battery kW means discharge. SOC change equals negative battery kW × elapsed seconds / 3,356.64 kJ. The electrical solver first limits engine generation and then scales motor or regenerative torque to meet charge, discharge and combined power bounds.
- The modeled power balance uses engine shaft kW + battery kW = signed net wheel kW + friction heat kW + conversion losses kW + auxiliary kW. The lesson applies rolling resistance and drag downstream of the calculated wheel torque.

## Estimated controls and losses

The following parameters are simulation choices. Toyota's detailed control logic and calibration are unavailable.

| Behavior | Model |
| --- | --- |
| Electric launch and assist | Up to 3,150 Nm requested across the axles. The engine joins after 0.35 s of sustained demand above 46% pedal, high speed above 57 km/h under power, or low SOC. Below 47% SOC it can join immediately. The rpm target rises with pedal and speed, limited to a 5,000 rpm/s slew after startup. |
| Engine and inverter | Bounded torque and power envelope, 60 kW assumed MG1 generation limit, 97% mechanical gear efficiency, 93% combined motor/inverter conversion, winding loss of 1.5 kW times squared torque fraction per machine. A fixed 0.5 kW auxiliary load tapers at the lower battery limit. |
| Battery | Starts at 60%. Operates between 40% and 80% with a 6 percentage point taper. Limits of 35 kW discharge and 25 kW charge also respect energy available within the time step. At low SOC the engine can recharge through MG1 at rest while MG2 balances the ring. |
| Rear assist | Up to 34% of requested axle torque at high pedal travel or detected front slip, subject to motor and DC power limits. No mechanical prop shaft connects the engine to the rear axle. |
| Pedal release | The lesson requests zero wheel torque on release to isolate the effect of road load. |
| Braking | Up to 4,900 Nm service demand. MG2 recovers up to 1,100 Nm at the axle with a fade from 8 to 3 km/h. Friction fills the deficit with a 64/36 split. Space requests rear friction only as a driving control. Rear regeneration, brake pressure dynamics and the production parking brake controller are omitted. |
| Road load | Rolling coefficient 0.012 and effective drag area 0.33 × 2.55 m². The city lesson assumes a level road. |

In the component viewer the steering input and pedal travel drive the joint and pedal animation. The suspension views show the attachment points and the separation path. These views do not simulate tire contact, body roll or suspension travel under load.

[Automation tests](../Source/Pearl/Tests/PearlHybridTests.cpp) exercise electric launch, slip response, hybrid assist, reverse, lift-off, blended braking, full and depleted packs, planetary identity and power balance. The speed sweep is a prescribed bench input. It does not establish acceleration times, fuel economy, stopping distances or safety performance. The model omits thermal limits, motor inertia, engine start energy, detailed engine maps, voltage sag and cell aging.
