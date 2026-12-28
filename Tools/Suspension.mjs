// Split the two axles packed together by Pearl Garage. Reuse source attributes
// (including compressed normals and linear vertex colors) for retained pieces.
const shafts = new Set(['Splined output shaft', 'Inner tripod housing', 'Retaining ring',
  'Half-shaft', 'Vibration damper', 'CV joint gaiter', 'Gaiter band', 'Shaft clip',
  'Outer CV joint', 'Axle stub'])
// Drop each complete source range before slicing the buffers. SteeringDetails
// rebuilds the castings, bellows, rod ends and column at the original pivots.
const replacedSteering = new Set(['Steering rack', 'Electric steering assist', 'Assist reduction housing',
  'Cooling fin', 'Steering rack boot fold', 'Tie rod end',
  'Outer tie-rod joint', 'Steering intermediate shaft', 'Pinion coupling'])
const replaced = new Set(['Rear SE coil spring', 'Rubber spring isolator', 'Rear spring seat',
  'Gas damper', 'Damper collar', 'Damper piston rod', 'Dust cover', 'Upper shock mount',
  'Damper bushing', 'Shock retaining nut', 'Lower shock mount'])

export function prepareSuspension(T, stock) {
  return stock.flatMap(mesh => {
    if (mesh.name === 'strut') return []
    if (!['suspension', 'rear', 'exhaust', 'powerSplit'].includes(mesh.name)) return [mesh]
    const src = mesh.geometry
    return mesh.userData.ranges.flatMap(r => {
      const rear = r.bounds.min.x > 0
      let id = mesh.name, name = r.name
      // Keep each catalog key. Only these ranges are replaced in the millimetre
      // frame below, without modifying the pinned Garage source.
      if (id === 'powerSplit') {
        if (name === 'Input hub') return []
      } else if (id === 'rear') {
        if (name.startsWith('Reduction gear') || ['Gear shoulder', 'Spider pinion', 'Pinion spindle'].includes(name)) return []
      } else if (id === 'exhaust') {
        if (name === 'Exhaust centre pipe') return []
      } else if (replacedSteering.has(name) || (!rear && name === 'Hub carrier')) return []
      else if (name === 'Inner tie rod' || name === 'Steering arm') id = 'steering'
      else if (rear) {
        if (replaced.has(name)) return []
        if (r.bounds.min.x > 1.5 && ['Crossmember', 'Pressed strengthening rib'].includes(name)) return []
        // Keep the original eyes of the spring link. Its tube is replaced by a pan.
        if (name === 'Rear lateral link') {
          if (r.bounds.min.x > 1.345 && r.bounds.max.y < 0.4) return []
          name = r.bounds.max.y < 0.4 ? 'Rear lower arm No. 1' : 'Rear upper control arm'
        }
        // The cradle and stabilizer travel together below the links.
        id = shafts.has(name) ? 'rearAxle' : r.offset[1] < -0.75 ? 'rearFrame' : 'rearLinks'
      }
      const geometry = new T.BufferGeometry()
      for (const [key, attr] of Object.entries(src.attributes)) {
        const sub = attr.array.subarray(r.first * attr.itemSize, r.end * attr.itemSize)
        geometry.setAttribute(key, new T.BufferAttribute(sub, attr.itemSize, attr.normalized))
      }
      geometry.setIndex(Array.from(src.index.array.subarray(r.indexStart, r.until), i => i - r.first))
      if (id === 'rear') {
        // Keep the gear cover outside the 41T wheel and the outer bearing.
        // Translate only this slice, whose positions are in the Garage frame.
        const end = name.startsWith('Gear case') || name.startsWith('Case ') ||
          ['Pinion cap', 'Cover rib', 'Bearing retainer'].includes(name) ||
          (name === 'Output seal' && r.bounds.min.z > 0)
        if (end) geometry.translate(0, 0, .031)
        if (r.bounds.min.z > 0) {
          // The positive bearing stack is outside the crown gear. Keep that
          // ordering when pulling it off the shaft in the exploded view.
          const travel = { 'Thrust washer': .334, 'Differential bearing': .389, 'Output seal': .638 }
          if (name in travel) r = { ...r, offset: [r.offset[0],r.offset[1],travel[name]] }
          if (name === 'Thrust washer') geometry.translate(0, 0, .005)
        }
        // Keep the differential cage inside the 181 mm axis separation
        // even where a motor casting rib faces a rotating corner.
        if (name.startsWith('Differential cage')) {
          geometry.translate(-1.345,-.364,0)
          if (name === 'Differential cage') {
            const angle = Math.atan2((r.bounds.min.y+r.bounds.max.y)/2-.364,(r.bounds.min.x+r.bounds.max.x)/2-1.345)
            geometry.rotateZ(-angle).scale(.85,.4,1).rotateZ(angle)
          } else geometry.scale(.83,.83,1)
          geometry.translate(1.345,.364,0)
        }
        if (name === 'Motor socket') {
          // Seat the connector on the barrel instead of through the stator.
          geometry.translate(0,-.473,0).scale(1,.55,1).translate(0,.495,0)
        }
      }
      const range = { name, offset: r.offset, first: 0, end: r.end - r.first,
        indexStart: 0, until: r.until - r.indexStart }
      return [{ name: id, geometry, material: mesh.material, matrixWorld: mesh.matrixWorld,
        userData: { ranges: [range] } }]
    })
  })
}

// Construct in Pearl's millimetre frame, X rearward and Y up. These are
// illustration coordinates constrained to the existing knuckles and wheel wells.
export function addSuspension(T, parent) {
  const groups = new Map()
  const finish = (color, metalness, roughness) => new T.MeshStandardMaterial({ color, metalness, roughness })
  // Dielectric top coats over steel. Keep piston rods, bolts and boots distinct.
  const enamel = finish(0x252629, 0.06, 0.34), coilPaint = finish(0x1c1d1e, 0.04, 0.28)
  // Only the front housing and its welded ears, tab and lower seat share the SE blue.
  const frontBlue = finish(0x1266b5, 0.06, 0.34)
  const paint = finish(0x38414c, 0.42, 0.36)
  const iron = finish(0x59616b, 0.61, 0.4), rubber = finish(0x1c2026, 0.04, 0.72)
  const zinc = finish(0xb8c1cc, 0.71, 0.28), chrome = finish(0xe4e7eb, 0.93, 0.14)
  const foam = finish(0xcdaf80, 0, 0.65)
  const up = new T.Vector3(0, 1, 0)
  const vector = a => new T.Vector3(...a)
  const tau = 2 * Math.PI
  function assembly(id, move) {
    if (!groups.has(id)) {
      const group = new T.Group()
      group.name = id
      group.scale.setScalar(0.001)
      groups.set(id, group)
      parent.add(group)
    }
    function part(name, material, geometry, dy = 0) {
      const mesh = new T.Mesh(geometry, material)
      mesh.name = name
      mesh.userData.offset = [move[0] / 1000, (move[1] + dy) / 1000, move[2] / 1000]
      groups.get(id).add(mesh)
    }
    function rod(name, mat, a, b, radius, dy = 0, sides = 18) {
      const from = vector(a), to = vector(b), axis = to.clone().sub(from)
      const g = new T.CylinderGeometry(radius, radius, axis.length(), sides)
      g.applyQuaternion(new T.Quaternion().setFromUnitVectors(up, axis.normalize()))
      part(name, mat, g.translate(...from.lerp(to, 0.5).toArray()), dy)
    }
    // Each radial profile is a closed section. Bore the seats, rubber eyes,
    // guides and shields so their fit is visible when the assembly separates.
    function turn(name, mat, origin, direction, profile, dy = 0) {
      const sides=Math.max(...profile.map(p=>p[0]))>35 ? 112 : 64
      const g = new T.LatheGeometry([...profile, profile[0]].map(p => new T.Vector2(...p)), sides)
      g.applyQuaternion(new T.Quaternion().setFromUnitVectors(up, vector(direction).normalize()))
      part(name, mat, g.translate(...origin), dy)
    }
    function plate(name, mat, outline, y, depth, holes = [], dy = 0) {
      const section = new T.Shape(outline.map(([x, z]) => new T.Vector2(x, -z)))
      for (const [x, z, radius] of holes) {
        const bore = new T.Path()
        bore.absarc(x, -z, radius, 0, tau, true)
        section.holes.push(bore)
      }
      const g = new T.ExtrudeGeometry(section, { depth: depth - 2, curveSegments: 9,
        bevelSegments: 2, bevelSize: 1, bevelThickness: 1 })
      part(name, mat, g.rotateX(-Math.PI / 2).translate(0, y + 1, 0), dy)
    }
    return { part, rod, turn, plate }
  }

  // Sweep the rear bridge aft of the e-axle while keeping both original
  // attachment pads at the cradle rails. The inner pressings follow the
  // straight run and the outer pair follow the swept shoulders.
  const bridge = assembly('rearFrame', [112, -881, 0])
  const shoulder = [[1664, 205], [1660, 216], [1548, 286], [1536, 304], [1536, 332],
    [1544, 339], [1613, 339], [1621, 331], [1621, 313], [1713, 251], [1720, 234]]
  bridge.plate('Crossmember', iron, [...shoulder, ...shoulder.map(([x,z]) => [x,-z]).reverse()], 266, 58)
  for (const side of [-1, 1]) {
    const bead = coords => bridge.plate('Pressed strengthening rib', paint,
      coords.map(([x,z]) => [x,z*side]), 259, 10)
    bead([[1670,110],[1714,110],[1714,142],[1670,142]])
    bead([[1595,267],[1624,249],[1654,284],[1627,302]])
  }

  // Route below the cradle, inside the spring link pivot and outboard of
  // the end bell. Rise into the existing silencer after crossing the bridge.
  const pipe = new T.CatmullRomCurve3([[128,287,0], [705,287,0], [838,271,-24],
    [954,233,-104], [1060,229,-175], [1167,229,-192], [1345,228,-191],
    [1455,221,-196], [1534,224,-237], [1635,227,-217], [1718,227,-201],
    [1774,251,-200]].map(vector))
  assembly('exhaust', [-41,-1440,0]).part('Exhaust centre pipe',
    finish(0xb9b0a3, .47, .38), new T.TubeGeometry(pipe, 86, 27, 16))

  // Generate a matched pair of spur gears at each of the model's fixed
  // centre distances. Sketch both involute flanks of each tooth in the XY
  // plane. The pitch thickness allows 0.20 mm backlash per wheel, and the
  // shorter addendum leaves clearance at the root of the mating pinion.
  const steel = finish(0x86919a, .51, .35), alloy = finish(0xbfc8cf, .51, .35)
  const counter = Math.hypot(101,46), motor = Math.hypot(165,75)
  function gear(x, z, teeth, distance, pair, bore, depth, spread, phase = 0) {
    const pitch = distance * teeth / pair, mod = 2 * distance / pair
    const pressure = Math.PI / 9, base = pitch * Math.cos(pressure)
    const root = pitch - 1.15 * mod, tip = pitch + .85 * mod
    const width = (Math.PI * mod / 4 - .10) / pitch + Math.tan(pressure) - pressure
    const shape = new T.Shape()
    const flank = []
    for (let i = 0; i <= 6; i++) {
      const r = T.MathUtils.lerp(Math.max(base,root),tip,i/6)
      const angle = Math.acos(base / r)
      flank.push([r,width - (Math.tan(angle)-angle)])
    }
    if (root < base) flank.unshift([root,flank[0][1]])
    const outline = [...flank.map(([r,a]) => [r,-a]), ...flank.reverse()]
    for (let i = 0; i < teeth; i++) {
      for (const [j,[r,a]] of outline.entries()) {
        const angle = (i + phase) * tau / teeth + a
        shape[i || j ? 'lineTo' : 'moveTo'](r*Math.cos(angle),r*Math.sin(angle))
      }
    }
    shape.closePath()
    const hole = new T.Path()
    hole.absarc(0,0,bore,0,tau,true)
    shape.holes.push(hole)
    const gearSet = assembly('rear',[45,-583,spread])
    const g = new T.ExtrudeGeometry(shape, {depth, bevelEnabled:false, curveSegments:24})
    gearSet.part('Reduction gear · ' + teeth + 'T',steel,g.translate(x,364,z-depth/2))
    const outer = root - 1.2
    gearSet.turn('Gear shoulder',alloy,[x,364,z+depth/2],[0,0,1],
      [[bore,0],[outer,0],[outer,2],[outer-.8,3],[bore,3]])
  }
  gear(1345+motor,107,15,motor-counter,56,10,28,466)
  gear(1345+counter,107,41,motor-counter,56,13,26,466)
  gear(1345+counter,65,18,counter,89,13,29,295,.5)
  gear(1345,65,71,counter,89,69,26,295)
  assembly('rear',[45,-583,278]).rod('Pinion spindle',steel,
    [1345+motor,364,13],[1345+motor,364,140],10,0,24)
  for (const sign of [-1,1]) {
    assembly('rear',[45,-583+sign*76,0]).turn('Spider pinion',steel,[1345,364+sign*27,0],[0,1,0],
      [[10.1,-10.5],[21,-10.5],[22,-9.5],[22,9.5],[21,10.5],[10.1,10.5]])
  }

  // Local distance from each mounting point along the damper or spring axis.
  function axis(kit, origin, direction = [0, 1, 0]) {
    const unit = vector(direction).normalize()
    const point = h => vector(origin).addScaledVector(unit, h).toArray()
    const tube = (name, mat, lo, hi, r, dy, sides) => kit.rod(name, mat, point(lo), point(hi), r, dy, sides)
    const shell = (name, mat, profile, dy) => kit.turn(name, mat, origin, direction, profile, dy)
    function coil(name, height, radius, turns, wire, dy) {
      // Close the pitch at the ends and taper the last turn onto each isolator.
      const path = Array.from({ length: 169 }, (_, i) => {
        const t = i / 168, a = turns * tau * t, r = radius - 9 * (2 * t - 1) ** 8
        const h = height * (t - 0.46 * Math.sin(tau * t) / tau)
        return new T.Vector3(r * Math.cos(a), h, r * Math.sin(a))
      })
      const g = new T.TubeGeometry(new T.CatmullRomCurve3(path), 320, wire, 24)
      g.applyQuaternion(new T.Quaternion().setFromUnitVectors(up, unit))
      kit.part(name, coilPaint, g.translate(...origin), dy)
    }
    return { point, tube, shell, coil }
  }
  for (const s of [-1, 1]) {
    const mirror = points => points.map(([x, z]) => [x, s * z])
    const links = assembly('rearLinks', [36, -637, s * 682])
    // Link the original two pivot eyes to a dished lower arm with an open
    // spring pan. The separate damper is supported by the axle carrier.
    const rim = [[1425, 267], [1491, 267], [1570, 444], [1573, 528],
      [1519, 623], [1403, 675], [1355, 662], [1406, 540], [1408, 438]]
    links.plate('Rear lower arm No. 2', paint, mirror(rim), 263, 21,
      [[1490, s * 493, 37], [1467, s * 359, 18], [1423, s * 609, 14]])
    for (const edge of [rim.slice(1, 6), [rim[0], rim[8], rim[7], rim[6]]]) {
      const curve = new T.CatmullRomCurve3(edge.map(([x, z]) => new T.Vector3(x, 284, z * s)))
      links.part('Rolled arm flange', iron, new T.TubeGeometry(curve, 27, 5, 8))
    }
    const bracket = assembly('rearFrame', [56, -881, s * 80])
    for (const d of [-1, 1]) {
      const px = 1403 + d * 42
      bracket.rod('Upper arm pivot bracket', paint, [px, 306, 332 * s], [px, 490, 332 * s], 15)
      bracket.rod('Upper arm bracket gusset', paint, [px + 59 * d, 314, 332 * s], [px, 464, 332 * s], 10)
    }
    const pivot = assembly('rearLinks', [16, -438, s * 700])
    pivot.rod('Rear upper arm pivot bolt', zinc, [1342, 490, 332 * s], [1464, 490, 332 * s], 8)
    for (const x of [1340, 1458])
      pivot.rod('Rear upper arm pivot fastener', zinc, [x, 490, 332 * s], [x + 10, 490, 332 * s], 13, 0, 6)
    const adjuster = axis(links, [1459, 280, 267 * s], [1, 0, 0])
    adjuster.tube('Rear toe adjuster bolt', zinc, -58, 60, 8)
    for (const x of [1417, 1495]) {
      links.rod('Rear alignment cam', iron, [x, 284, 267*s], [x + 6, 284, 267*s], 20)
      links.rod('Rear adjuster fastener', zinc, [x - 3, 280, 267*s], [x + 10, 280, 267*s], 13, 0, 6)
    }
    const spring = assembly('rearSpring', [130, -290, s * 935])
    const seat = axis(spring, [1490, 317, s * 493])
    seat.coil('Rear SE coil spring', 265, 61, 5.5, 8.4, 0)
    for (const d of [-1, 1]) {
      const h = d < 0 ? 0 : 265
      const profile = points => {
        const ring = points.map(([r, y]) => [r, h + d * y])
        return d < 0 ? ring.reverse() : ring
      }
      seat.shell('Rubber spring isolator', rubber, profile([[42, 5], [68, 5], [72, 9],
        [72, 17], [37, 17], [37, -1], [41, -1]]), d * 35)
      seat.shell('Rear spring seat', paint, profile([[32, 16], [70, 16], [74, 12], [77, 12],
        [73, 24], [60, 33], [32, 33]]), d * 70)
    }

    const shock = assembly('rearShock', [335, -255, s * 1020])
    const eye = [1487, 339, 621 * s]
    const ram = axis(shock, eye, [38, 425, -25 * s])
    const bush = axis(shock, eye, [0, 0, s])
    const carrier = assembly('rearLinks', [0, -532, 806 * s])
    const pin = axis(carrier, eye, [0, 0, s])
    carrier.rod('Shock carrier boss', iron, [1382, 352, 673*s], pin.point(39), 23)
    carrier.rod('Shock carrier web', iron, [1382, 301, 669*s], pin.point(39), 16)
    pin.tube('Rear axle carrier pin', zinc, -47, 39, 7)
    pin.tube('Carrier pin shoulder', iron, 23, 49, 16)
    bush.shell('Lower shock mount', enamel, [[20, -17], [24, -17], [25, -15], [25, 15], [24, 17], [20, 17]])
    bush.shell('Lower shock eye bushing', rubber, [[10, -20], [20, -20], [20, 20], [10, 20]])
    bush.shell('Shock eye sleeve', zinc, [[7, -23], [10, -23], [10, 23], [7, 23]])
    bush.shell('Shock plate washer', zinc, [[7,-27], [19,-27], [19,-23], [7,-23]], -56)
    bush.tube('Shock carrier pin nut', zinc, -40, -27, 12, -92, 6)
    ram.shell('Gas damper', enamel, [[0, 24], [11, 22], [17, 23], [23, 29], [26, 36],
      [26, 39], [26.6, 40], [26.6, 42], [26, 43], [26, 218], [27, 222],
      [27, 230], [24, 232], [10, 232], [10, 36], [0, 36]])
    ram.shell('Damper collar', iron, [[10, 232], [25, 232], [26, 235], [24, 242], [14, 245], [10, 245]])
    ram.tube('Damper piston rod', chrome, 164, 454, 9.8, 51)
    ram.shell('Rear bump stop', foam, [[10, 348], [17, 348], [20, 365], [17, 372], [22, 379],
      [22, 390], [19, 395], [23, 400], [23, 411], [10, 411]], 92)
    ram.shell('Dust cover', rubber, [[28, 252], [32, 252], [33, 260], [30, 265], [30, 398],
      [33, 407], [33, 416], [12, 416], [12, 411], [27, 405]], 74)
    const [mx, my, mz] = ram.point(427)
    const wings = [[-77,-12], [-62,-21], [-34,-22], [-16,-35], [16,-35], [34,-22],
      [62,-21], [77,-12], [77,12], [62,21], [34,22], [16,35], [-16,35], [-34,22], [-62,21], [-77,12]]
    shock.plate('Upper shock mount', iron, wings.map(([x,z]) => [mx+x,mz+z]), my - 8, 15,
      [[mx, mz, 21], [mx - 58, mz, 7], [mx + 58, mz, 7]], 141)
    for (const x of [mx - 58, mx + 58]) {
      const mount = axis(shock, [x, my, mz])
      mount.tube('Upper shock mount bolt', zinc, -16, 22, 6, 179)
      mount.tube('Shock flange head', zinc, -18, -8, 11, 179, 6)
    }
    ram.shell('Damper bushing', rubber, [[10, 415], [21, 415], [21, 434], [30, 435],
      [30, 443], [24, 450], [10, 450]], 186)
    ram.shell('Shock retaining washer', zinc, [[10,450],[24,450],[24,453],[23,454],[10,454]], 207)
    ram.tube('Shock retaining nut', zinc, 454, 465, 13, 224, 6)
    ram.tube('Shock stem', zinc, 452, 470, 7, 224)
    ram.shell('Shock dust cap', rubber, [[18, 454], [24, 454], [24, 465], [19, 474],
      [0, 477], [0, 473], [17, 470]], 269)

    const front = assembly('strut', [-105, -260, 855 * s])
    const fork = axis(front, [-1345, 424, 639 * s], [47, 420, -91 * s])
    // 48510/48520 housings, rolled edge and guide. Profile dimensions are
    // illustrative. The exposed stem passes through the seat and 48619 bearing.
    fork.shell('Front strut body', frontBlue, [[0, 7], [20, 7], [26, 10], [28, 14],
      [28, 225], [28.5, 225], [28.5, 233], [27, 236], [25, 241], [21, 243],
      [13, 243], [13, 203], [0, 203]])
    fork.shell('Front strut piston rod', chrome, [[0, 207], [12, 207], [12, 442],
      [11, 443], [8, 443], [8, 459], [0, 459]], 39)
    fork.shell('Front spring perch', frontBlue, [[28, 187], [32, 187], [32, 197],
      [57, 210], [73, 212], [79, 209], [80, 202], [83, 202], [82, 212],
      [74, 216], [59, 214], [28, 202]])
    fork.shell('Lower spring insulator', rubber, [[42, 209], [59, 213], [74, 214],
      [74, 219], [55, 216], [42, 215]], 25)
    const collar = axis(front, fork.point(224), [47, 420, -91 * s])
    collar.coil('SE front coil', 165, 65, 4.5, 8.5, 78)
    fork.shell('Front bump stop', foam, [[12, 312], [20, 312], [23, 344], [19, 348],
      [24, 352], [24, 380], [12, 380]], 97)
    const boot = [[30, 225], [33, 225]]
    for (let i = 0; i < 10; i++) boot.push([36, 230 + i * 15], [36, 235 + i * 15], [29, 240 + i * 15])
    fork.shell('Front strut bellows', rubber, [...boot, [30, 385], [14, 385], [14, 380], [26, 377]], 83)
    fork.shell('Upper spring insulator', rubber, [[14, 388], [51, 388], [59, 396], [73, 396],
      [73, 404], [14, 404]], 131)
    fork.shell('Upper spring seat', enamel, [[13,404],[70,404],[72,398],[75,398],
      [74,406],[71,408],[55,408],[47,411],[13,411]], 151)
    fork.shell('Front strut support bearing', zinc, [[13,411],[44,411],[46,413],
      [46,415],[43,415],[43,417],[46,417],[46,419],[44,421],[13,421]], 173)
    fork.shell('Front strut mount', rubber, [[13,421],[46,421],[49,424],[49,428],
      [46,431],[47,435],[32,435],[27,433],[21,435],[13,435]], 199)
    fork.shell('Front strut top plate', enamel, [[13,435],[65,435],[68,432],[71,432],
      [71,438],[68,441],[41,441],[38,443],[13,443]], 199)
    fork.tube('Front strut shaft nut', zinc, 443, 458, 16, 231, 6)
    fork.shell('Front strut cap', rubber, [[18,443], [21,443], [21,455], [16,463],
      [0,465], [0,461], [16,459]], 264)
    const [x, y, z] = fork.point(438)
    for (let i = 0; i < 3; i++) {
      const u = Math.cos(tau * i / 3) * 56, w = Math.sin(tau * i / 3) * 56
      const h = y + (91 * w - 47 * u) / 420
      const stud = axis(front, [x + u, h, z + s * w])
      stud.tube('Strut tower stud', zinc, -5, 23, 5, 199)
      stud.tube('Strut tower nut', zinc, 5, 15, 10, 231, 6)
    }
    // Stamped clevis ears follow the angle of the housing. Model both
    // through-holes on the same axes as the two transverse fasteners.
    const bolts = [[437, 674], [469, 666]]
    function upright(outline, x, thickness) {
      const cheek = new T.Shape(outline.map(([y,z]) => new T.Vector2(-s*z,y)))
      for (const [h, z] of bolts) {
        const hole = new T.Path()
        hole.absarc(-s*z, h, 8, 0, tau, true)
        cheek.holes.push(hole)
      }
      const g = new T.ExtrudeGeometry(cheek, { depth: thickness - 2, curveSegments: 9,
        bevelSegments: 2, bevelSize: 0.8, bevelThickness: 1 })
      return g.rotateY(Math.PI/2).translate(x - thickness/2 + 1,0,0)
    }
    // The carrier neck reaches both pins between the two ears. Keep the
    // bearing bore, the front knuckle pick target and its Garage explosion path.
    const neck = upright([[398,670],[395,710],[415,704],[476,681],[481,661],
      [473,652],[459,652],[416,662]], -1345, 46)
    const ring = new T.LatheGeometry([[54,653],[58,653],[62,658],[63,680],
      [63,711],[60,717],[26,717],[26,672],[54,672],[54,653]].map(p => new T.Vector2(...p)), 96)
      .rotateX(s*Math.PI/2).translate(-1345,364,0).toNonIndexed()
    const knuckle = new T.BufferGeometry()
    for (const key of ['normal','position'])
      knuckle.setAttribute(key, new T.Float32BufferAttribute(
        [...ring.attributes[key].array, ...neck.attributes[key].array], 3))
    assembly('suspension', [0,-532,806*s]).part('Hub carrier', iron, knuckle)
    for (const d of [-1, 1]) {
      const cheek = upright([[424,651],[424,681],[430,689],[474,681],
        [487,650],[493,620],[477,613],[427,625]], -1345 + 27*d, 8)
      front.part('Front knuckle clevis', frontBlue, cheek)
    }
    for (const [h, z] of bolts) {
      const bolt = axis(front, [-1345, h, s*z], [1, 0, 0])
      bolt.tube('Strut to knuckle bolt', zinc, -47, 47, 7)
      for (const p of [-42, 31]) bolt.tube('Knuckle bolt fastener', zinc, p, p + 11, 14, 0, 6)
    }
    front.rod('Stabilizer link tab', frontBlue, fork.point(230), [-1298, 650, 631*s], 12)
  }
}
