// A25A-FXS engine circuit. Pearl coordinates in mm, +X aft, +Y up, +Z left.
// Reuse EngineDetails' radiator, hoses, unions and end clips without cloning them.
export function addEngineCoolant(T, parent) {
  const g = new T.Group()
  g.name = 'cooling'
  g.scale.setScalar(.001)
  parent.add(g)
  const v = p => new T.Vector3(...p), tau = 2 * Math.PI
  const shift = (p, n, d) => v(p).addScaledVector(v(n), d).toArray()
  const X = [1, 0, 0], Z = [0, 0, 1]
  const material = (color, metalness, roughness) => new T.MeshStandardMaterial({ color, metalness, roughness })
  const cast = material(0xa1acb3, .66, .42), machined = material(0xd0d3cf, .83, .27)
  const zinc = material(0x978865, .72, .37), steel = material(0x63717b, .74, .36)
  const seal = material(0x883e32, .03, .66), rubber = material(0x171c21, .03, .7)
  const resin = material(0x30383e, .1, .43), dark = material(0x10161b, .08, .54)
  const brass = material(0xcc9551, .74, .32), winding = material(0xb9663d, .7, .35)
  const vane = material(0x495761, .3, .32), latch = material(0x7195a2, .12, .44)
  const add = (name, mat, geo, move, p, axis = Z) => {
    const m = new T.Mesh(geo, mat)
    if (p) m.position.copy(v(p))
    if (axis !== Z) m.quaternion.setFromUnitVectors(v(Z), v(axis).normalize())
    m.name = name
    m.userData.offset = move.map(x => x / 1000)
    g.add(m)
    return m
  }
  const box = (name, mat, p, size, move) => add(name, mat, new T.BoxGeometry(...size), move, p)
  const rod = (name, mat, a, b, r, move, r2 = r, sides = 24) => {
    const d = v(b).sub(v(a))
    const geo = new T.CylinderGeometry(r2, r, d.length(), sides).rotateX(Math.PI / 2)
    return add(name, mat, geo, move, v(a).lerp(v(b), .5).toArray(), d.toArray())
  }
  const tube = (name, mat, pts, r, move, n = pts.length * 4, sides = 14) => {
    const curve = new T.CatmullRomCurve3(pts.map(v))
    add(name, mat, new T.TubeGeometry(curve, n, r, sides), move)
  }
  const bore = (s, r, a = 0, b = 0) => {
    const hole = new T.Path()
    hole.absarc(a, b, r, 0, tau, true)
    s.holes.push(hole)
  }
  const plate = (name, mat, s, p, normal, depth, move, segments = 14) => {
    const geo = new T.ExtrudeGeometry(s, { depth, bevelEnabled: false, curveSegments: segments })
    add(name, mat, geo, move, p, normal)
  }
  const ring = (name, mat, p, axis, r, inner, depth, move) => {
    const s = new T.Shape()
    s.absarc(0, 0, r, 0, tau, false)
    bore(s, inner)
    plate(name, mat, s, p, axis, depth, move)
  }
  // Build a gasket face around an open port and its individual bosses.
  // For an X-facing casting the sketch's local u is -Z and local v is +Y.
  function flange(label, p, port, bosses, depth, move, fasteners) {
    const outline = new T.Shape()
    const disks = [[0, 0, port + 7], ...bosses.map(([y,z]) => [-z, y, 8.4])]
    for (let i = 0; i < 48; i++) {
      const a = i * tau / 48, u = Math.cos(a), w = Math.sin(a)
      const projection = ([x,y,r]) => x * u + y * w + r
      const [x,y,r] = disks.reduce((m,n) => projection(m) > projection(n) ? m : n)
      outline[i ? 'lineTo' : 'moveTo'](x + r*u, y + r*w)
    }
    outline.closePath()
    bore(outline, port)
    for (const [y,z] of bosses) bore(outline, 3.55, -z, y)
    plate(label + ' flange', cast, outline, p, X, depth, move, 7)
    const sign = p[0] < -1583 ? -1 : 1
    const face = sign < 0 ? p[0] : p[0] + depth
    const gasketX = sign < 0 ? p[0] + depth : p[0] - 2
    ring(label + ' gasket', seal, [gasketX,p[1],p[2]], X, port+4, port, 2, [move[0]*.54,move[1],move[2]])
    for (const [y,z] of bosses) {
      const at = d => [face + sign*d, p[1]+y, p[2]+z]
      rod(label + ' screw shank', steel, at(-depth-6), at(2), 3.2, fasteners, 3.2, 12)
      rod(label + ' washer', machined, at(0), at(1.5), 7, fasteners)
      rod(label + ' mounting bolt', zinc, at(1.5), at(7), 5.6, fasteners, 5.6, 6)
    }
  }
  // Spring clips have two raised ears. The clamp plane follows the local tangent.
  function clip(p, towards, radius, move) {
    const dir = v(towards).sub(v(p)).normalize()
    const mid = v(p).addScaledVector(dir, 7)
    const q = new T.Quaternion().setFromUnitVectors(v(Z), dir)
    ring('Bypass hose spring clip', machined, mid.clone().addScaledVector(dir,-3).toArray(),
      dir.toArray(), radius+1.1, radius-.2, 6, move)
    for (const side of [-1,1]) {
      const rel = new T.Vector3(2*side, radius+2.5, side).applyQuaternion(q)
      const ear = box('Bypass clip ear', steel, mid.clone().add(rel).toArray(), [1.6,7,5], move)
      ear.quaternion.copy(q)
    }
  }
  function hose(name, pts, r, move) {
    tube(name, rubber, pts, r, move)
    clip(pts[0], pts[1], r, move)
    clip(pts.at(-1), pts.at(-2), r, move)
  }

  // Water inlet housing 16032, four block fasteners. A radial outlet
  // carries the pump's discharge back to the block under the intake.
  const pump = [-1757,633,-248], mount = [-191,-267,-482], cover = [-272,-267,-743]
  const drive = [-258,-267,-633], wheel = [-258,-267,-523], throat = [-258,-267,-425]
  const port = [-1702,691,-249]
  flange('Water pump block', port, 17, [[35,0],[-7,35],[-7,-35],[-65,41]],
    21, mount, [-412,-267,-496])
  tube('Water pump discharge', cast, [port,[-1724,691,-249],[-1750,681,-249],[-1775,661,-249]],
    20, mount)
  for (const z of [-270,-229]) {
    rod('Water pump casting rib', cast, [-1702,704,z], [-1768,658,z], 4, mount, 5, 9)
  }
  rod('Water pump lower stay', cast, [-1700,626,-208], [-1738,620,-216], 7, mount, 9)
  const at = d => shift(pump, Z, d)
  const shell = 'Water pump cover ', rotor = 'Water pump rotor '
  const sleeve = (name, mat, d, e, r, inner, move) =>
    ring(name, mat, at(d), Z, r, inner, e-d, move)
  const disk = (name, mat, d, e, r, move, top = r) =>
    rod(name, mat, at(d), at(e), r, move, top, 40)
  disk(shell+'motor cap', resin, -74,-67,33,cover,38)
  sleeve(shell+'motor can', cast, -67,-20,38,34,cover)
  for (let i = 0; i < 10; i++) {
    const a = tau*i/10
    const radial = (r,d) => [pump[0]+r*Math.cos(a),pump[1]+r*Math.sin(a),pump[2]+d]
    rod(shell+'motor rib', cast, radial(38,-63), radial(38,-21), 2,cover,2,8)
    rod('Water pump stator winding', winding, radial(27,-61), radial(27,-23), 6,drive,6,12)
  }
  sleeve('Water pump stator core', steel, -64,-21,34,32.9,drive)
  sleeve('Water pump bearing', brass, -67,-58,10,4.25,drive)
  disk(rotor+'shaft', machined, -66,13,4.1,wheel)
  disk(rotor+'magnet', steel, -57,-23,17.5,wheel)
  sleeve(shell+'rear plate', cast, -20,-15,46,5,cover)
  sleeve(shell+'volute', cast, -15,16,46,41,mount)
  sleeve(shell+'lip seal', seal, 16,18,44,40,throat)
  sleeve(shell+'inlet face', cast, 18,23,46,18,throat)
  disk(rotor+'backplate', vane, -12,-9,36,wheel)
  disk(rotor+'hub', machined, -9,12,11,wheel,6)
  for (let i = 0; i < 7; i++) {
    const s = new T.Shape()
    s.moveTo(8,-2).quadraticCurveTo(25,-1,32,16).lineTo(30,17)
      .quadraticCurveTo(22,2,8,1).closePath()
    const blade = new T.ExtrudeGeometry(s, {depth:19,bevelEnabled:false,curveSegments:9})
    add(rotor+'swept vane', vane, blade.rotateZ(tau*i/7), wheel, at(-9))
  }
  // C23, two rows of three contacts on the electric pump.
  box('Water pump C23 socket', resin, [-1791,613,-291], [23,25,30], cover)
  box('Water pump C23 insulator', dark, [-1803,613,-291], [4,19,24], cover)
  for (const y of [609,617]) for (const z of [-299,-291,-283])
    rod('Water pump C23 terminal', brass, [-1804,y,z],[-1810,y,z],1.25,cover,1.25,8)
  const plug = [-383,-275,-716]
  box('Water pump C23 connector', resin, [-1816,613,-291],[22,21,26],plug)
  box('Water pump connector catch', latch, [-1813,625,-291],[17,4,11],plug)

  // Separate two-bolt thermostat inlet. Leave the center open so that the
  // spring, valve disc and capsule can be read from either end when separated.
  const inlet = [-258,-267,-260], stat = [-258,-267,-344], bolts = [-258,-267,-178]
  sleeve(shell+'thermostat socket', cast, 23,41,24,19,throat)
  sleeve('Thermostat seal', seal, 41,44,26,18,stat)
  sleeve(shell+'inlet flange', resin, 44,50,27,19,inlet)
  sleeve(shell+'thermostat housing', resin, 50,82,23,19,inlet)
  disk('Thermostat valve disc', machined, 42,44,18.5,stat)
  disk('Thermostat wax capsule', brass, 30,57,7,stat)
  disk('Thermostat valve stem', machined, 55,78,2.8,stat)
  const helix = Array.from({length:81}, (_,i) => {
    const a = i*tau*5/80
    return [pump[0]+14*Math.cos(a),pump[1]+14*Math.sin(a),pump[2]+45+i*28/80]
  })
  tube('Thermostat return spring', machined, helix, 1.35,stat,120,8)
  rod('Thermostat bridge', steel, [-1775,633,-174],[-1739,633,-174],3,stat)
  for (const sign of [-1,1]) {
    const seat = d => [-1757+sign*28,633+sign*13,pump[2]+d]
    rod(shell+'thermostat boss', cast, seat(21),seat(42),8,throat)
    rod(shell+'thermostat ear', resin, seat(42),seat(51),8,inlet)
    rod('Thermostat screw shank', steel, seat(31),seat(52),3,bolts)
    rod('Thermostat mounting bolt', zinc, seat(51),seat(57),5.6,bolts,5.6,6)
  }
  const lower = [-1677,597,-142], upper = [-1684,776,-345]
  tube(shell+'lower hose elbow', resin, [at(81),[-1757,633,-155],[-1740,627,-142],
    [-1712,615,-142],[-1692,602,-142],lower],17,inlet)
  // No. 7 leaves the thermostat near the manifold. Preserve space around
  // the separate inverter pump at (-1790,616,-18).
  const frontBypass = [-360,-147,-199]
  rod(shell+'bypass union', resin, [-1757,654,-181],[-1757,662,-181],9,inlet)
  hose('Water bypass hose No. 7', [[-1757,659,-181],[-1757,679,-181],
    [-1752,697,-160],[-1748,702,-114],[-1748,702,-93]],8.5,frontBypass)
  tube('Water bypass pipe No. 2', steel, [[-1748,702,-96],[-1748,702,-68],
    [-1741,694,-28],[-1730,693,20],[-1720,715,40],[-1720,759,40]],7,frontBypass)
  ring('Intake bypass pipe collar', zinc, [-1720,752,40], [0,1,0],9,6,7,frontBypass)

  // The head has separate radiator and heater takeoffs on opposite faces.
  const hot = [-200,-91,-670]
  flange('Engine water outlet', [-1701,786,-345],13,[[26,-11],[-22,-12],[-19,14]],
    12,hot,[-305,-91,-670])
  rod('Engine water outlet neck', resin, upper,[-1693,786,-345],15,hot,16)
  tube('Engine water outlet branch', resin, [[-1699,786,-345],[-1715,774,-345],
    [-1718,749,-337],[-1718,733,-337]],8,hot)
  hose('Water outlet bypass hose', [[-1718,733,-337],[-1718,718,-337],
    [-1725,707,-321],[-1725,707,-300]],8,hot)
  tube('Water bypass pipe No. 3', steel, [[-1725,707,-302],[-1725,707,-230],
    [-1725,725,-159],[-1725,729,-77],[-1728,729,-40],[-1740,750,-39]],6,frontBypass)
  rod('Intake bypass pipe socket', resin, [-1740,750,-39],[-1751,772,-39],7,frontBypass)
  // Stop at the manifold-side attachment points. The small external
  // branches to the EGR and throttle hardware are outside this assembly.
  for (const [z,x,y,anchor] of [[40,-1720,746,15],[-39,-1742,749,-19]]) {
    const seat = [x,771,anchor]
    rod('Water bypass pipe mounting tab', steel, [x,y,z],seat,6,frontBypass)
    rod('Water bypass pipe support', resin, seat,[x,779,anchor],8,frontBypass)
    rod('Water bypass retainer bolt', zinc, [x-5,771,anchor],[x-11,771,anchor],6,frontBypass,6,6)
  }

  // The flow-shutting valve is inline with the heater inlet. A second
  // quick coupling on a separate pipe returns to the bypass outlet.
  const rear = [95,-223,431], flow = [216,-230,583], back = [138,-303,691]
  flange('Water bypass outlet', [-1477,797,55],12,[[25,7],[-23,10],[-19,-9]],
    13,rear,[212,-205,413])
  rod('Water bypass outlet casting', cast, [-1467,797,55],[-1449,797,55],20,rear,19)
  const heater = [312,-269,496]
  const bracket = [132,-215,508]
  box('Water hose clamp bracket', steel, [-1408,794,72],[116,4,13],bracket)
  box('Water hose bracket web', steel, [-1408,788,67],[116,11,3],bracket)
  box('Water hose bracket upright', steel, [-1465,800,74],[7,46,7],bracket)
  for (const y of [785,815]) {
    rod('Water hose bracket foot', cast, [-1479,y,72],[-1468,y,72],6,rear)
    rod('Water hose bracket bolt', zinc, [-1462,y,72],[-1457,y,72],5.5,bracket,5.5,6)
  }
  for (const supply of [true,false]) {
    const y = supply ? 814 : 793, z = supply ? 51 : 101
    const atX = x => [x,y,z]
    const move = supply ? flow : back
    const label = supply ? 'Heater inlet' : 'Heater return'
    const foot = x => [x,supply ? 806 : 778,supply ? 51 : 83]
    tube(label+' outlet stub', resin, [[-1456,797,55],[-1448,supply ? 806 : 778,supply ? 51 : 67],
      foot(-1431),foot(-1420)],10,rear)
    hose(supply ? 'Water bypass valve hose' : 'Heater return bypass hose',
      [foot(-1422),foot(-1406),atX(-1384),atX(-1368)],12,move)
    rod(supply ? 'Flow shutting valve' : 'Heater return pipe No. 2',
      resin,atX(-1371),atX(-1325),supply ? 16 : 10,move)
    ring(label+' joint rib', steel, atX(-1368),X,supply ? 18 : 12,9,3,move)
    if (supply) {
      rod('Bypass valve actuator', resin,atX(-1348),[-1348,838,51],13,move)
      rod('Bypass valve actuator rim', dark,[-1348,836,51],[-1348,842,51],14,move)
      box('Bypass valve socket', resin,[-1348,830,68],[17,13,20],move)
      box('Bypass valve electrical connector', latch,[-1348,830,84],[15,12,15],[227,-220,623])
    }
    const x = supply ? -1356 : -1370
    rod(label+' support strap', steel,atX(x),[x,794,72],5,move)
    rod(label+' bracket bolt', zinc,[x,795,72],[x,802,72],5,move,5,6)
    rod(label+' spigot', resin,atX(-1327),atX(-1308),10,move)
    rod(label+' quick connector', resin,atX(-1319),atX(-1298),14,heater)
    ring(label+' retaining clip', machined,atX(-1316),X,15.5,13.5,3,heater)
    tube(label+' hose to bulkhead', rubber,[atX(-1300),atX(-1289),
      [-1275,y+6,z+4],[-1254,y+8,z+4]],12,heater)
  }

  // Cabin side of JPP 87H466A. The 87107A heater radiator and its two
  // crimped pipes stay together. Both tubes clear the transverse brake
  // lines above them before sweeping around the driver's edge of the core.
  const core = [399,137,-218], retainer = [318,113,70]
  const cx = -1020, left = -123, right = 85, rows = 26
  const center = (left+right)/2
  for (const y of [642,766]) {
    const top = y > 700
    rod('Cabin heater header', cast, [cx,y,left-3],[cx,y,right+8],11,core)
    box('Cabin heater header seam', machined, [cx,top?757:651,center],
      [24,2.2,right-left+8],core)
    rod('Cabin heater end cap', steel,[cx,y,left-5],[cx,y,left-3],11.3,core)
    ring('Cabin heater pipe crimp', machined,[cx,y,right+4],Z,11.5,8.1,8,core)
  }
  // Form the fin pack from narrow pleated strips. A through-view between
  // adjacent flat tubes remains open even when the cutaway is disabled.
  const pleats = []
  for (let i=0; i<=rows; ++i) {
    const z = left + i*8
    box('Cabin heater flat tube', cast,[cx,704,z],[21,106,2],core)
    if (i === rows) break
    const strip = new T.Shape()
    // The sketch normal rotates from +Z to +X, so local u equals -Z.
    const u = j => -(z+(j%2===0 ? .92 : 7.08))
    const h = j => 651.5 + j*104.6/32
    strip.moveTo(u(0),h(0))
    for (let j=1; j<=32; ++j) strip.lineTo(u(j),h(j))
    for (let j=32; j>=0; --j) strip.lineTo(u(j),h(j)+.55)
    pleats.push(strip.closePath())
  }
  plate('Cabin heater core', steel,pleats,[cx-9.5,0,0],X,19,core)
  for (const z of [left-2,right+2])
    box('Cabin heater side rail', machined,[cx,704,z],[24,111,2],core)

  // The two original hose ends are staggered across the Pearl dash panel.
  // Orient the common grommets on those centers, keeping two real bores.
  const span = Math.hypot(25,10.5), phi = Math.atan2(10.5,25)
  function grommet(label, x, r, depth, mat, move) {
    const outline = new T.Shape()
    outline.absarc(25,10.5,r,phi-Math.PI/2,phi+Math.PI/2,false)
    outline.absarc(-25,-10.5,r,phi+Math.PI/2,phi+3*Math.PI/2,false)
    outline.closePath()
    for (const sign of [1,-1]) bore(outline,8.6,sign*25,sign*10.5)
    plate(label,mat,outline,[x,811.5,80],X,depth,move)
  }
  grommet('Cabin heater dash grommet',-1249,16,7,rubber,[254,-85,235])
  grommet('Cabin heater pipe grommet',-1229,21,8,dark,[270,18,152])
  grommet('Cabin heater pipe clamp',-1217,12,6,resin,retainer)
  for (const sign of [-1,0,1]) {
    const d = sign*(span+10)
    box('Cabin heater clamp tab', resin,[-1214,811.5+d*Math.sin(phi),80-d*Math.cos(phi)],
      [10,5,5],retainer)
  }
  for (const inlet of [true,false]) {
    const y = inlet ? 822 : 801, z = inlet ? 55 : 105
    const neck = x => [x,y,z]
    const pipe = inlet ?
      [[-1184,808,55],[-1155,765,60],[-1110,745,74],[-1071,731,111],
        [-1040,711,119],[cx,683,120],[cx,655,118],[cx,642,110],[cx,642,92]] :
      [[-1183,796,105],[-1153,779,105],[-1108,778,106],[-1061,781,114],
        [-1035,775,123],[cx,766,117],[cx,766,92]]
    const name = inlet ? 'Cabin heater inlet pipe' : 'Cabin heater return pipe'
    tube(name, machined,[neck(-1262),neck(-1254),neck(-1235),neck(-1207),...pipe],
      8.5,core,62,18)
    ring('Cabin heater pipe bead', machined,neck(-1254),X,10,8.3,3,core)
    ring('Cabin heater hose clip', steel,neck(-1266),X,13.4,11.7,7,heater)
    for (const side of [-1,1])
      box('Cabin heater hose clip ear', steel,[-1262.5+side*1.5,y+15,z+side*2],[4,7,1.8],heater)
  }
}
