# 2022 RAV4 Hybrid SE AWD suspension

This model represents the U.S. XA50 Hybrid SE with electronic AWD and Japanese production. The parts references below cover the conventional hybrid. The rendering keeps Pearl Garage's 2,690 mm wheelbase. [Dimensions.mjs](../Tools/Dimensions.mjs) corrects front and rear track to 1,600 and 1,619 mm.

## What changed

The original garage already drew two rear dampers, two rear springs, two front struts, control arms, stabilizers and subframes. The rear shocks shared the broad suspension group, so the original wheels and brakes selection excluded them. The lower shock eyes had no carrier pin and the coil seats had no shaped supporting pan. The original front strut compressed the visible coil into a short band above the tire.

| Group | Geometry and inspection detail |
| --- | --- |
| `strut` | Each front MacPherson strut now has a separate knuckle clevis and bolts, satin blue damper with a rolled lip, piston rod, coil, lower perch, insulators, bellows, bump stop, bearing, tower mount, studs and cap. |
| `suspension` | The front wishbones, crossmember, stabilizer, joints and half-shafts retain the original steering pivots. The bearing carriers meet the revised hub positions. The steering rack and tie rods now belong to `steering`. |
| `rearFrame` | Existing rear subframe and anti-roll bar with added brackets for the upper arms. |
| `rearLinks` | Trailing and upper arms, lower arms No. 1 and No. 2, toe adjuster, carriers and hubs. The formed No. 2 arm supports the coil. Each axle carrier holds a pin for the lower shock eye. |
| `rearSpring` | Separate coil with upper and lower seats and isolators. |
| `rearShock` | Outboard damper with bushed lower eye, plate washer and nut, rod, bump stop, shield, two-bolt upper support and capped stem. |
| `rearAxle` | The two existing rear CV half-shafts retain separate drive motion. |

The front knuckle now has a bearing bore and a neck between two stamped ears. The bolts share their axes with holes in both ears and the neck. The rod passes through annular spring seats, a separate bearing and the top mount. The rear coil stays inboard of the shock on its supporting arm. The owner's SE has blue front strut housings. The painted body, welded lower seat, clevis and stabilizer tab use blue enamel (sRGB `#1266B5`, roughness 0.34). Front and rear coils remain black (`#1C1D1E`, 0.28). Rear shocks, upper seats and plates keep dark enamel (`#252629`, 0.34). Rods use polished metal (0.14) and boots use matte rubber (0.72). These are visual targets for the owner's car, not measured Toyota paint values.

The exploded view moves each shock and coil outward farther than its hub and spreads the mount hardware vertically. These paths illustrate the interfaces. They do not prescribe service steps.

## Evidence and confidence

- **High confidence in the layout.** [Toyota's U.S. 2022 RAV4 brochure, page 25](https://www.toyota.com/content/dam/toyota/brochures/pdf/2022/rav4_ebrochure.pdf#page=25) lists the sport-tuned MacPherson front and multi-link rear suspension with stabilizer bars for Hybrid SE.
- **High confidence in the rear mounting interfaces.** The [2022 RAV4 HV rear shock diagram and installation description](https://estimateca.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM100000002205T.html) identifies the [axle carrier pin with washer and nut](https://estimateca.mymitchell.com/t3Portal/document/rm/RM3510U/images/C403180C01.png) and [two upper support bolts](https://estimateca.mymitchell.com/t3Portal/document/rm/RM3510U/images/C403183N01.png). The [rear lower arm description](https://estimateca.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM1000000022072.html) and [hybrid AWD rear member reference](https://estimateca.mymitchell.com/t3Portal/document/rm/RM3510U/xhtml/RM1000000022075.html) establish the supporting arm, cam hardware and rear cradle.
- **Assembly order.** The XA50 Japan-built [front diagram](https://toyotaepc.com/toyota/rav4-jpp/US/front-spring-shock-absorber) identifies the 48510/48520 housings, 48158 isolator, 48331 stop, 48559 cover, 48619 bearing and 48603/48609 supports. The [rear diagram](https://toyotaepc.com/toyota/rav4-jpp/US/rear-spring-shock-absorber) separates the spring and damper. These are catalog callouts, not VIN-selected service part numbers.
- **Assembly references.** The Japan-production [front suspension parts catalog](https://www.toyotapartsdeal.com/parts-list/2022-toyota-rav4-jpp/power_train_chassis/front_spring_shock_absorber.html) and [rear suspension parts catalog](https://www.toyotapartsdeal.com/parts-list/2022-toyota-rav4-jpp/power_train_chassis/rear_spring_shock_absorber.html) list multiple build variants. The [front exploded diagram](https://www.sparksparts.com/oem-parts/toyota-2019-2024-toyota-rav4-strut-4851080a76) and [rear exploded diagram](https://www.oemgenuineparts.com/oem-parts/toyota-shock-absorber-485308z095) informed assembly order only. The diagrams do not establish an exact replacement part number for this vehicle.
- **Illustrative geometry.** Coordinates, contours, clearances, visible spring turns, fastener sizes and finishes are artistic approximations fitted to the existing model. The scene has no surveyed Toyota hardpoints, measured damper curves or validated suspension dynamics. Some castings and bushings remain simplified.

## Verification

Run `node --test Tools/ExportPearl.test.mjs Tools/ExteriorWinding.test.mjs` from the project root. The checks read the exported faces and vertices. They verify two separate dampers and springs, aligned pin and eye centres, a supported lower spring seat, separation during travel, the front strut stacks, and the original overall extents.
