// Original cutaway geometry, in Pearl Garage millimetres (+X aft, +Y up).
// Convert vertices and service travel to metres once, before export.
export function addEngineDetails(T, parent) {
  const group = name => {
    const g = new T.Group()
    g.name = name
    parent.add(g)
    return g
  }
  const manifold = group('manifold'), cooling = group('cooling')
  const material = (color, metalness, roughness) =>
    new T.MeshStandardMaterial({ color, metalness, roughness })
  const alloy = material(0xb7c1c6, .77, .38), steel = material(0x76838b, .78, .4)
  const inox = material(0xad967d, .83, .35), weld = material(0x816449, .74, .46)
  const rubber = material(0x1b2227, .04, .72), resin = material(0x343d44, .13, .43)
  const fins = material(0x4e5b61, .59, .56), copper = material(0xcb8962, .63, .3)
  const vec = p => new T.Vector3(...p)
  const put = (g, name, geo, mat, travel) => {
    const mesh = new T.Mesh(geo.scale(.001, .001, .001), mat)
    mesh.name = name
    mesh.userData.offset = travel.map(n => n * .001)
    g.add(mesh)
  }
  const box = (g, name, mat, p, size, move) =>
    put(g, name, new T.BoxGeometry(...size).translate(...p), mat, move)
  const link = (g, name, mat, a, b, r, move, end = r, n = 20) => {
    const d = vec(b).sub(vec(a))
    const rot = new T.Quaternion().setFromUnitVectors(vec([0, 1, 0]), d.clone().normalize())
    const geo = new T.CylinderGeometry(end, r, d.length(), n)
    put(g, name, geo.applyQuaternion(rot).translate(...vec(a).lerp(vec(b), .5).toArray()), mat, move)
  }
  const tube = (g, name, mat, pts, r, move) => {
    const path = new T.CatmullRomCurve3(pts.map(vec))
    put(g, name, new T.TubeGeometry(path, 5 * pts.length, r, 16, false), mat, move)
  }

  // The eight head flanges are part of engineInternals.js. Bridge the
  // four front ports to the original curved intake moulding in engine.js.
  const fuel = [-350, 2, -520], intake = [-310, -265, -485]
  const outlet = [129, -827, -531], shield = [275, -786, -548]
  const ports = [-295, -195, -95, 5]
  for (const [i, z] of ports.entries()) {
    const step = z + 145
    const runner = [87, -624, -453 + step * .32]
    tube(manifold, 'Intake runner coupler', resin, [
      [-1708, 800, z], [-1731, 800, z], [-1771, 779, z - step * .08],
      [-1800, 790, -269 + i * 85],
    ], 23, intake)
    link(manifold, 'Intake clamp', steel, [-1723, 800, z], [-1715, 800, z], 25, intake)
    link(manifold, 'Port injector', alloy, [-1747, 835, z], [-1734, 809, z], 8, fuel)
    link(manifold, 'Injector seal', rubber, [-1743, 827, z], [-1740, 821, z], 11, fuel)
    box(manifold, 'Injector plug', resin, [-1753, 822, z], [19, 14, 19], fuel)
    // Stagger inner/outer tubes at the collector so the paths remain
    // separate until they enter its four quadrants.
    const dx = Math.abs(step) === 150 ? 19 : -19
    tube(manifold, 'Exhaust runner', inox, [
      [-1458, 800, z], [-1425, 800, z], [-1387 + dx, 789, z - .13 * step],
      [-1362 + dx, 752, -145 + step * .46], [-1349 + dx, 710, -145 + Math.sign(step) * 20],
    ], 19.5, runner)
    link(manifold, 'Exhaust socket', steel, [-1457, 800, z], [-1445, 800, z], 27, runner)
    link(manifold, 'Runner weld', weld, [-1446, 800, z], [-1441, 800, z], 22, runner)
  }
  link(manifold, 'Fuel rail', alloy, [-1747, 835, -320], [-1747, 835, 32], 10, fuel)
  for (const z of [-320, 32]) {
    link(manifold, 'Rail union', copper, [-1747, 835, z - 6], [-1747, 835, z + 6], 12, fuel, 12, 6)
  }
  // Match the incoming tangent of the garage's 54 mm downpipe exactly.
  const flange = [-1297, 616, -138]
  const axis = vec([56, -131, 16]).normalize()
  const at = t => vec(flange).addScaledVector(axis, -t).toArray()
  link(manifold, 'Exhaust collector', inox, [-1349, 714, -145], at(81), 52, outlet, 49)
  link(manifold, 'Front catalyst', steel, at(82), at(30), 49, outlet)
  link(manifold, 'Collector reducer', inox, at(30), flange, 49, outlet, 27)
  link(manifold, 'Downpipe flange', alloy, at(6), at(-5), 39, outlet)
  for (const t of [32, 80]) link(manifold, 'Rolled seam', alloy, at(t + 2), at(t - 2), 52, outlet)
  const wrap = new T.CylinderGeometry(55, 55, 46, 36, 1, true, -.4, 4.8)
  wrap.applyQuaternion(new T.Quaternion().setFromUnitVectors(vec([0, 1, 0]), axis))
  put(manifold, 'Manifold heat insulator', wrap.translate(...at(56)), alloy, shield)
  link(manifold, 'Air fuel ratio sensor', steel, [-1355, 703, -189], [-1367, 713, -234], 10, outlet, 10, 6)
  link(manifold, 'Sensor insulator', alloy, [-1367, 713, -234], [-1372, 718, -253], 7, outlet)

  // Thin stacked heat exchangers between the SE bumper beam and the
  // dedicated, lower inverter cooler. Keep the two coolant paths separate.
  const condenser = [-860, 29, 0], core = [-694, 29, 0]
  const shroud = [-550, 29, 0], fan = [-455, 29, 0]
  for (const [x, depth, height, label, move] of [
    [-2015, 11, 382, 'A/C condenser', condenser],
    [-1994, 17, 423, 'Engine radiator', core],
  ]) {
    box(cooling, label + ' core', fins, [x, 574, 0], [depth, height, 650], move)
    for (let i = -22; i <= 22; i++) {
      box(cooling, label + ' flat tube', steel, [x, 574 + i * height / 46, 0], [depth + 1, 2.5, 652], move)
    }
    for (let i = -48; i <= 48; i++) {
      box(cooling, label + ' fin', alloy, [x, 574, i * 6.65], [depth + 1.5, height, .65], move)
    }
    for (const s of [-1, 1]) {
      box(cooling, label + ' header', x === -2015 ? alloy : resin,
        [x, 574, 338 * s], [depth + 6, height + 4, 26], move)
      box(cooling, label + ' stay', steel, [x, 574 + s * (height / 2 + 4), 0], [depth + 3, 8, 700], move)
    }
  }
  link(cooling, 'Receiver drier', alloy, [-2014, 404, 364], [-2014, 729, 364], 12, condenser)
  // A moulded shroud with a real through-hole and a swept seven-blade rotor.
  const plate = new T.Shape()
  plate.moveTo(-325, -210).lineTo(325, -210).lineTo(325, 210).lineTo(-325, 210).closePath()
  const opening = new T.Path()
  opening.absarc(0, 0, 191, 0, 2 * Math.PI, true)
  plate.holes.push(opening)
  const mould = new T.ExtrudeGeometry(plate, { depth: 5, bevelEnabled: false, curveSegments: 40 })
  put(cooling, 'Fan shroud', mould.rotateY(Math.PI / 2).translate(-1984, 574, 0), resin, shroud)
  const ring = new T.CylinderGeometry(191, 191, 27, 80, 1, true)
  put(cooling, 'Fan throat', ring.rotateZ(Math.PI / 2).translate(-1968, 574, 0), rubber, shroud)
  for (let i = 0; i < 7; i++) {
    const path = new T.Shape()
    path.moveTo(40, -13).quadraticCurveTo(126, -35, 173, -59)
    path.quadraticCurveTo(187, -26, 183, 9).quadraticCurveTo(108, 33, 40, 10).closePath()
    const blade = new T.ExtrudeGeometry(path, { depth: 3, bevelEnabled: true, bevelSegments: 2,
      bevelSize: .7, bevelThickness: .75, curveSegments: 7 })
    blade.rotateX(.19).rotateY(Math.PI / 2).rotateX(i * 2 * Math.PI / 7)
    put(cooling, 'Radiator fan blade', blade.translate(-1965, 574, 0), resin, fan)
  }
  link(cooling, 'Fan hub', rubber, [-1979, 574, 0], [-1955, 574, 0], 49, fan, 43, 36)
  link(cooling, 'Brushless fan motor', steel, [-1956, 574, 0], [-1931, 574, 0], 37, shroud)
  link(cooling, 'Fan motor cap', resin, [-1932, 574, 0], [-1926, 574, 0], 30, shroud)
  for (let i = 0; i < 5; i++) {
    const a = i * 2 * Math.PI / 5
    const p = r => [-1948, 574 + r * Math.cos(a), r * Math.sin(a)]
    link(cooling, 'Shroud spoke', resin, p(34), p(194), 6, shroud)
    link(cooling, 'Spoke mounting ear', resin, p(194), [-1980, ...p(194).slice(1)], 6, shroud)
  }
  for (const s of [-1, 1]) {
    const z = s * 338
    for (const y of [373, 774]) box(cooling, 'Shroud clip', resin, [-1980, y, s * 324], [12, 14, 14], shroud)
    link(cooling, 'Radiator support cushion', rubber, [-1994, 792, z], [-1994, 819, z], 12, core)
  }
  const neck = [-1994, 792, -288]
  link(cooling, 'Radiator filler neck', resin, neck, [-1994, 835, -288], 15, core)
  link(cooling, 'Radiator cap', alloy, [-1994, 835, -288], [-1994, 846, -288], 23, core)
  for (const [label, route, move] of [
    ['Upper radiator hose', [[-1987, 740, -338], [-1940, 740, -338], [-1867, 721, -350],
      [-1754, 718, -347], [-1709, 752, -345], [-1684, 776, -345]], [-380, -109, -350]],
    ['Lower radiator hose', [[-1987, 390, 338], [-1959, 390, 338], [-1958, 314, 318],
      [-1866, 309, 206], [-1761, 358, -60], [-1724, 509, -122], [-1677, 597, -142]], [-360, -409, 198]],
  ]) {
    tube(cooling, label, rubber, route, 16, move)
    for (const [a, b] of [[0, 1], [route.length - 1, route.length - 2]]) {
      const p = vec(route[a]), tangent = vec(route[b]).sub(p).normalize()
      const end = d => p.clone().addScaledVector(tangent, d).toArray()
      link(cooling, 'Radiator hose union', resin, end(-2), end(12), 18, move)
      link(cooling, 'Hose spring clip', alloy, end(12), end(20), 17, move)
    }
  }
}
