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
    if (mesh.name !== 'suspension') return [mesh]
    const src = mesh.geometry
    return mesh.userData.ranges.flatMap(r => {
      const rear = r.bounds.min.x > 0
      let id = mesh.name, name = r.name
      if (replacedSteering.has(name)) return []
      if (name === 'Inner tie rod' || name === 'Steering arm') id = 'steering'
      else if (rear) {
        if (replaced.has(name)) return []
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
  const blue = finish(0x006acb, 0.27, 0.26), paint = finish(0x38414c, 0.42, 0.36)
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
      const g = new T.LatheGeometry([...profile, profile[0]].map(p => new T.Vector2(...p)), 28)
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
      const g = new T.TubeGeometry(new T.CatmullRomCurve3(path), 168, wire, 12)
      g.applyQuaternion(new T.Quaternion().setFromUnitVectors(up, unit))
      kit.part(name, blue, g.translate(...origin), dy)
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
    bush.shell('Lower shock mount', blue, [[20, -17], [24, -17], [25, -15], [25, 15], [24, 17], [20, 17]])
    bush.shell('Lower shock eye bushing', rubber, [[10, -20], [20, -20], [20, 20], [10, 20]])
    bush.shell('Shock eye sleeve', zinc, [[7, -23], [10, -23], [10, 23], [7, 23]])
    bush.shell('Shock plate washer', zinc, [[7,-27], [19,-27], [19,-23], [7,-23]], -56)
    bush.tube('Shock carrier pin nut', zinc, -40, -27, 12, -92, 6)
    ram.shell('Gas damper', blue, [[8, 21], [18, 21], [25, 30], [26, 36], [26, 218],
      [27, 222], [27, 230], [24, 234], [10, 234], [10, 31], [8, 29]])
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
    ram.tube('Shock retaining washer', zinc, 450, 454, 24, 207)
    ram.tube('Shock retaining nut', zinc, 454, 465, 13, 224, 6)
    ram.tube('Shock stem', zinc, 452, 470, 7, 224)
    ram.shell('Shock dust cap', rubber, [[18, 454], [24, 454], [24, 465], [19, 474],
      [0, 477], [0, 473], [17, 470]], 269)

    const front = assembly('strut', [-105, -260, 855 * s])
    const fork = axis(front, [-1345, 424, 639 * s], [47, 420, -91 * s])
    fork.tube('Front strut body', blue, 0, 243, 28)
    fork.tube('Front strut piston rod', chrome, 207, 422, 12, 39)
    fork.shell('Front spring perch', blue, [[27, 187], [38, 187], [71, 204], [79, 201],
      [83, 202], [82, 212], [74, 216], [59, 214], [27, 202]])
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
    fork.tube('Upper spring seat', paint, 404, 411, 73, 151)
    fork.tube('Front strut support bearing', zinc, 411, 421, 46, 173)
    fork.tube('Front strut mount', rubber, 421, 435, 55, 199)
    fork.tube('Front strut top plate', paint, 435, 443, 71, 199)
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
    for (const d of [-1, 1])
      front.rod('Front knuckle clevis', paint, [-1345 + 28*d, 405, 675*s], [-1337 + 28*d, 495, 636*s], 15)
    for (const h of [424, 465]) {
      const bolt = axis(front, [-1345, h, s * (h === 424 ? 664 : 650)], [1, 0, 0])
      bolt.tube('Strut to knuckle bolt', zinc, -56, 56, 7)
      for (const p of [-54, 43]) bolt.tube('Knuckle bolt fastener', zinc, p, p + 11, 14, 0, 6)
    }
    front.rod('Stabilizer link tab', paint, fork.point(230), [-1298, 650, 631*s], 12)
  }
}
