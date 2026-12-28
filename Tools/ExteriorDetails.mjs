import assert from 'node:assert/strict'

// Garage 9082d7e batches the front ribbons into the cowl and the rear blade
// into the liftgate. Split only the affected buffers, on complete ranges.
// The rear arm, pivot cap, motor and gearbox remain original Pearl geometry.
export function prepareExterior(T, stock) {
  let front = 0, rear = 0, filler = 0
  const result = stock.flatMap(mesh => {
    if (mesh.name === 'bay') {
      // The garage places a stand-alone neck with black cap in the same
      // inspection category as the coolant bottles. Keep all six surfaces.
      const ranges = mesh.userData.ranges.map(r => {
        if (r.name !== 'Coolant reservoir') return r
        const {min,max} = r.bounds
        if (Math.abs(min.x+max.x+3.83) > .006 || Math.abs(min.z+max.z+1.004) > .006) return r
        ++filler
        return {...r,name:max.y<.956 ? 'Washer filler neck' : 'Washer filler cap'}
      })
      return [{ name:mesh.name, material:mesh.material, matrixWorld:mesh.matrixWorld,
        geometry:mesh.geometry, userData:{ ...mesh.userData,ranges } }]
    }
    if (mesh.name !== 'shell' && mesh.name !== 'liftgate') return [mesh]
    const ranges = mesh.userData.ranges
    const remove = ranges.findIndex(r => {
      const vertices = r.end - r.first, indices = r.until - r.indexStart
      if (mesh.name === 'shell' && r.name === 'Windshield and cowl' && vertices === 162 && indices === 600) {
        front++
        return true
      }
      if (mesh.name === 'liftgate' && r.name === 'Rear wiper arm and blade' && vertices === 231 && indices === 1152) {
        rear++
        return true
      }
      return false
    })
    if (remove < 0) return [mesh]
    return [ranges.slice(0,remove),ranges.slice(remove+1)].filter(rs => rs.length).map(rs => {
      const { first, indexStart } = rs[0], { end, until } = rs.at(-1)
      const geometry = new T.BufferGeometry()
      for (const [name,attr] of Object.entries(mesh.geometry.attributes)) {
        const slice = attr.array.subarray(first*attr.itemSize,end*attr.itemSize)
        geometry.setAttribute(name, new T.BufferAttribute(slice,attr.itemSize,attr.normalized))
      }
      const faces = mesh.geometry.index.array.subarray(indexStart,until)
      geometry.setIndex(Array.from(faces, i => i-first))
      const kept = rs.map(r => ({ ...r, first:r.first-first, end:r.end-first,
        indexStart:r.indexStart-indexStart, until:r.until-indexStart }))
      return { name:mesh.name, matrixWorld:mesh.matrixWorld, material:mesh.material,
        geometry, userData:{ ...mesh.userData, ranges:kept } }
    })
  })
  assert.equal(front,1,'Expected one original pair of windshield wipers')
  assert.equal(rear,1,'Expected one original rear wiper blade')
  assert.equal(filler,6,'Expected the original RH washer inlet and cap')
  return result
}

// Parked wiper and washer assemblies. All dimensions are millimetres in
// Pearl's vehicle frame. +X is rearward, +Y up, +Z toward the driver.
export function addExteriorDetails(T, parent) {
  const vec = (...v) => new T.Vector3(...v)
  const up = vec(0,1,0)
  const finish = (color,metalness,roughness) => new T.MeshStandardMaterial({color,metalness,roughness})
  const black = finish(0x20252a,.12,.47), enamel = finish(0x303439,.43,.31)
  const rubber = finish(0x14181b,.02,.73), zinc = finish(0x9fa7ae,.73,.32)
  const steel = finish(0x646e75,.64,.41), resin = finish(0xe0e0cf,.03,.51)
  const group = new T.Group()
  group.name = 'washers'
  group.scale.setScalar(.001)
  parent.add(group)
  function piece(name,mat,geo,p,move) {
    const mesh = new T.Mesh(geo,mat)
    mesh.name = name
    mesh.position.copy(p)
    mesh.userData.offset = move.map(d => d/1000)
    group.add(mesh)
    return mesh
  }
  function rod(name,mat,a,b,r,move,sides=16,end=r) {
    const axis = b.clone().sub(a)
    const geo = new T.CylinderGeometry(end,r,axis.length(),sides)
    const mesh = piece(name,mat,geo,a.clone().lerp(b,.5),move)
    mesh.quaternion.setFromUnitVectors(up,axis.normalize())
    return mesh
  }
  function hose(name,mat,path,r,move) {
    const curve = new T.CatmullRomCurve3(path)
    piece(name,mat,new T.TubeGeometry(curve,path.length*5,r,8),vec(),move)
  }
  // Closed sections, ordered counterclockwise looking into the last end.
  function loft(name,mat,outline,rows,move) {
    const count = outline.length, last = (rows.length-1)*count
    const positions = [], indices = []
    for (const row of rows)
      for (const [x,y] of outline) positions.push(...row(x,y).toArray())
    for (let base=0; base<last; base+=count) {
      for (let i=0; i<count; ++i) {
        const a=base+i, b=base+(i+1)%count
        indices.push(a,b,b+count, a,b+count,a+count)
      }
    }
    const cap = T.ShapeUtils.triangulateShape(outline.map(p => new T.Vector2(...p)),[])
    for (const [a,b,c] of cap) indices.push(c,b,a, last+a,last+b,last+c)
    const geo = new T.BufferGeometry()
    geo.setAttribute('position',new T.Float32BufferAttribute(positions,3))
    geo.setIndex(indices)
    geo.computeVertexNormals()
    return piece(name,mat,geo,vec(),move)
  }
  const oblong = [[-1,-.65],[-.78,-1],[.78,-1],[1,-.65],[1,.65],[.78,1],[-.78,1],[-1,.65]]
  function frame(p,tangent,normal) {
    const width = normal.clone().cross(tangent).normalize()
    const height = tangent.clone().cross(width).normalize()
    return (x,y) => p.clone().addScaledVector(width,x).addScaledVector(height,y)
  }
  const shape = (pose,w,h,rise=0) => (x,y) => pose(x*w,y*h+rise)

  // Fits to the bottom glass rows in the pinned Garage export. They follow
  // the painted cowl and the rake of the liftgate even near the blade tips.
  const front = z => vec(-1063.79+.000231*z*z,1220.09-.0000358*z*z,z)
  const rear = z => vec(2166.93-.0000476*z*z,1326.16-.000142*Math.max(0,z-290)**2,z)
  const frontNormal = z => vec(-.545,.838,.00031*z).normalize()
  const rearNormal = z => vec(.70,.716,.000066*z+.00017*Math.max(0,z-290)).normalize()

  // Toyota 2022 SightLine fitment table, AXAL54. Length follows the rubber
  // edge along the glass, so solve each half in arc length about its clip.
  function blade(label,center,length,isRear,move) {
    const glass = isRear ? rear : front, normal = isRear ? rearNormal : frontNormal
    const sample = z => frame(glass(z),glass(z+.1).sub(glass(z-.1)),normal(z))
    const halfSteps = 16
    function half(side) {
      const path = []
      let z = center
      for (let j=0; j<halfSteps; ++j) {
        const step = length/(2*halfSteps)
        let dz = side*step
        for (let k=0; k<5; ++k) dz *= step/glass(z).distanceTo(glass(z+dz))
        z += dz
        path.push(sample(z))
      }
      return path
    }
    const rows = [...half(-1).reverse(),sample(center),...half(1)]
    loft(label+' wiping edge',rubber,[[0,0],[1.2,3.6],[3,5],[3,7],[-3,7],[-3,5],[-1.2,3.6]],rows,move)
    for (const side of [-1,1])
      loft(label+' spring rail',steel,oblong,rows.map(p => (x,y) => p(4.1*side+1.3*x,6+.75*y)),move)
    const cover = rows.map((pose,i) => {
      const t = Math.abs(i/halfSteps-1)
      return (x,y) => pose(x*(1-.24*t*t),7+y*(1-.52*t*t))
    })
    loft(label+' blade fairing',black,[[-8,0],[8,0],[8,3],[5,6],[-5,12],[-8,9]],cover,move)
    for (const n of [0,rows.length-2])
      loft(label+' blade end cap',enamel,oblong,rows.slice(n,n+2).map(p => shape(p,7,4.6,9.5)),move)
    const clip = [-29,-23,20,29].map((d,i) =>
      shape(sample(center+d),i===0||i===3 ? 9 : 12,i===0||i===3 ? 6 : 10,18))
    loft(label+' blade adapter',enamel,oblong,clip,move)
    const mount = sample(center)
    rod(label+' adapter pin',steel,mount(-12.6,21),mount(12.6,21),3.3,move,12)
    return mount(0,25)
  }
  const cowl = [-228,1530,0]
  const pivots = []
  // Toyota JPP figure 854266. The two arms share one motor and linkage.
  for (const [side,z,center,length] of [[1,645,248,650],[-1,-28,-484,400]]) {
    const label = side>0 ? 'Driver wiper' : 'Passenger wiper'
    const arm = [-266,1780,side*52]
    const tip = blade(label,center,length,false,[-293,1870,side*92])
    const pivot = vec(-1135+.000234*z*z,1185-.000031*z*z,z)
    const axis = frontNormal(z)
    const station = d => pivot.clone().addScaledVector(axis,d)
    const shaft = (name,mat,a,b,r,move,sides=16,r2=r) =>
      rod(label+' '+name,mat,station(a),station(b),r,move,sides,r2)
    pivots.push(station(-65))
    shaft('pivot bearing',steel,-72,-12,13,cowl,18,10)
    shaft('pivot boot',rubber,-11,4,17,cowl,20,12)
    shaft('spindle',zinc,-18,24,5.1,cowl)
    shaft('arm boss',enamel,3,15,13.5,arm,20)
    shaft('retaining nut',zinc,15,22,9,[-285,1820,side*52],6)
    shaft('pivot cap',black,15,24,13.2,[-311,1860,side*52],20,12)
    const start = station(10)
    const path = new T.CatmullRomCurve3([
      start,start.clone().add(vec(-4,7,-42)),
      front(z-130).addScaledVector(frontNormal(z-130),24).add(vec(-39,-20,0)),
      tip.clone().add(vec(-14,-3,78)),tip
    ])
    const rows = Array.from({length:17},(_,i) => {
      const p=path.getPointAt(i/16)
      return frame(p,path.getTangentAt(i/16),frontNormal(p.z))
    })
    loft(label+' arm heel',enamel,oblong,
      rows.slice(0,6).map((p,i) => shape(p,11-.5*i,6-.3*i)),arm)
    loft(label+' arm',enamel,oblong,
      rows.slice(4).map((p,i) => shape(p,7.5-.23*i,3.3-.1*i)),arm)
    rod(label+' hinge rivet',steel,rows[4](-10,0),rows[4](10,0),3.4,arm)
  }
  // The rear adapter seats on Pearl's existing arm at Z = 221 mm.
  blade('Rear wiper',221,305,true,[1780,1920,0])

  const [left,right] = pivots
  const drive = vec(-1051,1081,116)
  const joint = p => p.clone().add(vec(-28,-34,2))
  const axle = drive.clone().add(vec(-29,11,0))
  const link = (name,mat,a,b,r,sides=16) => rod(name,mat,a,b,r,cowl,sides)
  link('Front wiper linkage backbone',steel,left,right,12)
  for (const p of pivots) {
    const mount = p.clone().add(vec(-12,0,p===left?38:-38))
    link('Front wiper mounting lug',steel,p,mount,12)
    link('Front wiper isolator',rubber,mount.clone().add(vec(0,-8,0)),mount.clone().add(vec(0,8,0)),13)
    link('Front wiper mounting bolt',zinc,mount.clone().add(vec(0,8,0)),mount.clone().add(vec(0,15,0)),7,6)
    link('Front wiper bell crank',enamel,p,joint(p),7)
    link('Front wiper link socket',black,joint(p),joint(p).add(vec(0,10,0)),11)
  }
  link('Front wiper synchronizing link',zinc,joint(left),joint(right),6)
  link('Front wiper motor',enamel,drive,drive.clone().add(vec(0,0,97)),30,24)
  link('Front wiper gearbox',steel,drive.clone().add(vec(-13,-9,0)),drive.clone().add(vec(13,9,0)),38,24)
  link('Front wiper motor bracket',steel,drive,right,10)
  link('Front wiper motor crank',zinc,drive,axle,8)
  link('Front wiper drive link',steel,axle,joint(right),6)
  piece('Front wiper motor plug',black,new T.BoxGeometry(24,18,28),drive.clone().add(vec(2,-30,68)),cowl)

  // JPP 8503, washer reservoir behind the RH bumper. The curved inlet
  // continues the original Garage filler and cap at (-1915,798,-503).
  const jar = [-350,320,-600]
  const base = (x,y,z,rx,rz) => (a,b) => vec(x+a*rx,y,z-b*rz)
  const reservoir = [
    base(-1890,462,-646,54,65),base(-1890,474,-646,65,75),
    base(-1890,590,-646,65,75),base(-1890,608,-646,68,78),
    base(-1890,629,-646,68,78),base(-1901,665,-630,58,69),
    base(-1908,718,-615,49,57),base(-1908,735,-615,37,46)
  ]
  loft('Washer reservoir',resin,oblong,reservoir,jar)
  loft('Washer reservoir seam',resin,oblong,
    [base(-1890,605,-646,71,81),base(-1890,612,-646,71,81)],jar)
  // Leave enough bend radius for the outside wall of the wide fill tube.
  const inlet = new T.CurvePath()
  inlet.add(new T.CubicBezierCurve3(vec(-1915,802,-503),vec(-1915,778,-503),
    vec(-1915,766,-517),vec(-1915,766,-541)))
  inlet.add(new T.LineCurve3(vec(-1915,766,-541),vec(-1915,766,-577)))
  inlet.add(new T.CubicBezierCurve3(vec(-1915,766,-577),vec(-1915,766,-601),
    vec(-1908,752,-615),vec(-1908,728,-615)))
  piece('Washer inlet',resin,new T.TubeGeometry(inlet,32,21,16),vec(),jar)
  rod('Washer inlet seal',rubber,vec(-1908,732,-615),vec(-1908,740,-615),28,jar)
  for (const [x,y,z] of [[-1933,651,-689],[-1860,564,-714],[-1890,554,-575]]) {
    const side = z<-630 ? -1 : 1
    const p = d => vec(x,y,z+side*d)
    rod('Washer mounting tab',resin,p(-17),p(17),14,jar)
    rod('Washer mounting bolt',zinc,p(17),p(24),7,jar,6)
  }
  const port = vec(-1814,516,-655)
  const tap = port.clone().add(vec(0,0,22))
  rod('Washer pump grommet',rubber,vec(-1834,516,-655),port,16,jar)
  rod('Washer pump',black,port.clone().add(vec(0,-14,0)),port.clone().add(vec(0,61,0)),17,jar,20)
  rod('Washer pump outlet',black,port,tap,7,jar,12)
  piece('Washer pump connector',black,new T.BoxGeometry(22,19,15),vec(-1814,580,-655),jar)
  rod('Washer level switch',black,vec(-1947,505,-656),vec(-1971,505,-656),14,jar)
  piece('Washer level connector',black,new T.BoxGeometry(19,17,23),vec(-1973,505,-656),jar)

  // The two hoses leave a common pump and separate at the RH wheelhouse.
  const feed = vec(-1212,1086,-622), elbow = vec(-1220,1098,-644)
  for (const [name,from,to,d] of [['Front',port,feed,0],['Rear',tap,elbow,13]]) {
    hose(name+' washer supply',rubber,[from,vec(-1813,530,-692-d),
      vec(-1830,688,-702-d),vec(-1788,821,-682-d),vec(-1610,877,-665-d),
      vec(-1370,970,-651-d),to],3.8,jar)
  }
  const splitter = vec(-1158,1144,0), hood = [-430,2020,0]
  hose('Washer hose to valve',rubber,[feed,vec(-1148,1110,-498),
    vec(-1142,1124,-211),splitter],3.7,hood)
  rod('Washer hose valve',black,vec(-1158,1144,-19),vec(-1158,1144,19),7,hood)
  for (const side of [-1,1]) {
    const z = side*388
    const nozzle = vec(-1111,1170,z)
    hose('Windshield washer branch',rubber,[splitter,vec(-1165,1142,z*.58),
      vec(-1151,1143,z),nozzle],3.4,hood)
    const block = piece('Windshield washer nozzle',black,new T.BoxGeometry(19,10,17),nozzle,hood)
    block.rotation.z = .34
    rod('Windshield jet insert',steel,nozzle,nozzle.clone().add(vec(11,4,0)),2.2,hood,10)
  }
  // JPP 8504, routed beside the RH pillar into the painted liftgate cap.
  const gate = [1270,2060,0], boot = vec(1816,1550,-340)
  hose('Rear washer roof hose',rubber,[elbow,vec(-977,1121,-714),vec(-821,1219,-708),
    vec(-562,1386,-667),vec(-336,1528,-603),vec(-106,1573,-598),vec(523,1605,-582),
    vec(1108,1598,-584),vec(1566,1540,-558),vec(1732,1541,-349),boot],3.6,[0,1810,0])
  const rearJet = vec(1944,1558,0)
  hose('Rear washer cap hose',rubber,[boot,vec(1850,1566,-284),
    vec(1899,1576,-160),vec(1939,1572,-28),rearJet],3.6,gate)
  piece('Rear washer nozzle',black,new T.BoxGeometry(21,11,18),rearJet,gate)
  rod('Rear washer jet insert',steel,rearJet,vec(1948,1551,0),2.2,gate,10)
}
