// XA50 second row, in millimetres. The dimensions fit Pearl's existing hard
// points, not a production drawing. The original four pillar belts, five
// buckles, dual console vents and dome harness are already in the Garage.
export function addCabinDetails(T, parent) {
  const cabin = new T.Group()
  cabin.name = 'cabin'
  cabin.scale.setScalar(.001)
  parent.add(cabin)

  // Follow the corresponding upholstery, console and roof in the exploded view.
  const seat = [.08, 1.25296, -.01664], consoleBox = [-.22, 1.07, 0], roof = [0, 1.94, 0]
  const finish = (color, roughness = .53, metalness = .02) =>
    new T.MeshStandardMaterial({ color, roughness, metalness })
  const nylon = finish(0x353940), shadow = finish(0x101319), edge = finish(0x535861)
  const webbing = finish(0x47494e, .86), selvedge = finish(0x303339, .83)
  const steel = finish(0xb5bdc4, .28, .75), legend = finish(0xc5cacf)
  const lens = finish(0xd8dce0, .3), prism = finish(0xbec7ce, .34)

  function mesh(offset, name, material, geometry, p) {
    const item = new T.Mesh(geometry, material)
    item.name = name
    item.position.set(...p)
    item.userData.offset = offset
    cabin.add(item)
    return item
  }

  // Rounded rectangular mouldings face +X, with optional tilt about Z.
  function trim(offset, name, material, p, [depth, height, width], r = 0, tilt = 0) {
    if (!r) return mesh(offset, name, material, new T.BoxGeometry(depth, height, width).rotateZ(tilt), p)
    const bevel = Math.min(depth * .18, r * .21, .6)
    const a = width / 2 - bevel, b = height / 2 - bevel
    r = Math.min(r, a * .99, b * .99)
    const s = new T.Shape()
    s.moveTo(-a + r, -b)
    s.lineTo(a - r, -b); s.quadraticCurveTo(a, -b, a, -b + r)
    s.lineTo(a, b - r); s.quadraticCurveTo(a, b, a - r, b)
    s.lineTo(-a + r, b); s.quadraticCurveTo(-a, b, -a, b - r)
    s.lineTo(-a, -b + r); s.quadraticCurveTo(-a, -b, -a + r, -b)
    const geometry = new T.ExtrudeGeometry(s, {
      depth: depth - 2 * bevel, bevelSize: bevel, bevelThickness: bevel,
      bevelSegments: 1, curveSegments: 3,
    }).translate(0, 0, bevel - depth / 2).rotateY(Math.PI / 2).rotateZ(tilt)
    return mesh(offset, name, material, geometry, p)
  }

  // The center restraint exits the top of the wide backrest, on the passenger
  // side of the armrest. Wrap it over the crown and in front of both receivers.
  const z = -157
  trim(seat, 'Center belt shoulder guide', nylon, [1019, 1179.5, z], [7, 38, 66], 8, Math.PI / 2)
  trim(seat, 'Center belt guide slot', shadow, [1017, 1183, z], [1.5, 9, 54], 3, Math.PI / 2)
  const path = [
    [1017, 1183], [1016, 1186], [1007, 1186], [996, 1183], [985, 1176],
    [976, 1164], [972, 1150], [881, 800], [877, 786], [867, 772],
    [853, 763], [826, 755], [813, 747], [807, 737], [805, 722], [808, 684],
  ]
  // Sweep the webbing with a small true thickness so it also reads edge-on.
  const outline = new T.Shape()
  const sides = path.map(([x, y], i) => {
    const a = path[Math.max(0, i - 1)], b = path[Math.min(path.length - 1, i + 1)]
    const n = new T.Vector2(a[1] - b[1], b[0] - a[0]).setLength(.7)
    return [new T.Vector2(x + n.x, y + n.y), new T.Vector2(x - n.x, y - n.y)]
  })
  outline.setFromPoints([...sides.map(s => s[0]), ...sides.reverse().map(s => s[1])])
  const strip = width => new T.ExtrudeGeometry(outline, { depth: width, bevelEnabled: false })
  mesh(seat, 'Rear center shoulder belt', webbing, strip(43), [0, 0, z - 21.5])
  for (const side of [-1, 1])
    mesh(seat, 'Belt woven edge', selvedge, strip(1.5), [0, 0, z + (side < 0 ? -23 : 21.5)])

  // Parked latch plate with an open locking window. Position its collar and
  // steel insert in the same frame as the inclined straight run of webbing.
  const angle = -.254
  function latch(name, material, d, h, w, size, radius) {
    const p = new T.Vector3(d, h, w).applyAxisAngle(new T.Vector3(0, 0, 1), angle)
    trim(seat, name, material, [884.9 + p.x, 815 + p.y, z + p.z], size, radius, angle)
  }
  latch('Center belt latch collar', nylon, -3.5, 0, 0, [6, 22, 56], 5)
  latch('Center belt threading slot', shadow, -6.6, 1, 0, [.7, 6, 46], 2)
  latch('Center belt latch shoulder', steel, -5, -13, 0, [3, 6, 30], 2)
  for (const side of [-1, 1])
    latch('Center belt latch rail', steel, -5, -24, side * 10, [3, 17, 6], 1)
  latch('Center belt latch tongue', steel, -5, -35, 0, [3, 6, 26], 2)

  // Rearward face of the center console is X=209.5 below the existing vents
  // (Y=612 at their lower lip). Show the two charge-only ports with lids open.
  trim(consoleBox, 'Rear charge panel bezel', shadow, [210.8, 554, 0], [4, 43, 85], 6)
  trim(consoleBox, 'Rear charge panel', nylon, [213.2, 554, 0], [2, 37, 78], 4)
  for (const side of [-1, 1]) {
    const c = side * 17
    trim(consoleBox, 'Rear charge socket recess', shadow, [214.7, 554, c], [1.5, 27, 29], 3)
    trim(consoleBox, 'Rear USB-C charging port', steel, [215.7, 551, c], [1, 4.9, 11.2], 2.3)
    trim(consoleBox, 'USB-C socket well', shadow, [216.2, 551, c], [.45, 3.5, 9.5], 1.7)
    trim(consoleBox, 'USB-C contact blade', edge, [216.5, 551, c], [.45, .85, 6.8], .3)
    trim(consoleBox, 'USB charge symbol', legend, [215.6, 559, c], [.4, 4, 7.5], .6)
    trim(consoleBox, 'USB charge symbol terminal', legend, [215.6, 559, c + 4.2], [.4, 2, 1])
    mesh(consoleBox, 'Charge lid hinge', nylon, new T.CylinderGeometry(2, 2, 29, 12)
      .rotateX(Math.PI / 2), [216, 569, c])
    trim(consoleBox, 'Raised USB charging lid', nylon, [229, 574, c], [2.4, 28, 29], 3, -1.205)
    trim(consoleBox, 'USB lid finger lip', edge, [241.4, 579, c], [3, 3, 15], 1, -1.205)
  }

  // The existing roof loom terminates at (903,1620,0). The rear LED fixture
  // seats against the headliner, with an unlit prismatic lens and slide switch.
  function lamp(name, material, p, size, radius) {
    trim(roof, name, material, p, size, radius, -Math.PI / 2)
  }
  lamp('Rear dome lamp gasket', shadow, [903, 1619, 0], [5, 85, 135], 13)
  lamp('Rear dome lamp housing', nylon, [903, 1613, 0], [11, 82, 132], 12)
  lamp('Rear dome lamp lens', lens, [910, 1606, 0], [4, 56, 117], 8)
  for (let i = -12; i <= 12; i++)
    lamp('Dome lens prism', prism, [910, 1603.8, i * 4.25], [.6, 46, .9], 0)
  lamp('Rear dome switch track', shadow, [871, 1607, 0], [1.5, 10, 43], 4)
  lamp('Rear dome light switch', edge, [871, 1604.5, 0], [4.5, 9, 16], 2)
  for (const i of [-1, 0, 1])
    lamp('Dome switch knurl', nylon, [871, 1602, i * 3.5], [.7, 6, 1], 0)
}
