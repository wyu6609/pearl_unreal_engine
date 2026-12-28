// US XA50 HV, under the driver's instrument panel. Layout references:
// Toyota E395079C02, A435243, A435245 and C338835E10. The 3D envelope,
// brackets and wire bends are illustrative. Only the pedal branch is traced.
// Source millimetres: X aft, Y up, Z toward the driver's door.
export function addHybridController(T, parent) {
  const group = new T.Group()
  group.name = 'hybridControl'
  parent.add(group)
  const ecu = [-85,155,170], loom = [-45,124,-18]
  const mat = (color, metalness=.06, roughness=.43) =>
    new T.MeshStandardMaterial({ color, metalness, roughness })
  const resin = mat(0x252a30), lip = mat(0x41494e), dark = mat(0x11171c,.02,.64)
  const zinc = mat(0x95a4ab,.72,.36), steel = mat(0xc0c5c4,.77,.31)
  const nylon = mat(0xd5d3bf), grey = mat(0x879298), brass = mat(0xc9a265,.7,.31)
  const V = p => new T.Vector3(...p)
  function add(name, material, geo, move=ecu) {
    const mesh = new T.Mesh(geo.scale(.001,.001,.001), material)
    mesh.name = name
    mesh.userData.offset = move.map(v => v*.001)
    group.add(mesh)
  }
  function block(name, material, p, size, move=ecu, bevel=0) {
    let geo
    if (bevel) {
      const [w,h,d] = size, x=w/2, y=h/2, c=bevel
      const profile = new T.Shape()
      profile.moveTo(-x+c,-y)
      for (const q of [[x-c,-y],[x,-y+c],[x,y-c],[x-c,y],[-x+c,y],[-x,y-c],[-x,-y+c]])
        profile.lineTo(...q)
      profile.closePath()
      geo = new T.ExtrudeGeometry(profile,{depth:d,bevelEnabled:false}).translate(0,0,-d/2)
    } else geo = new T.BoxGeometry(...size)
    add(name,material,geo.translate(...p),move)
  }
  function boss(name, material, p, r, depth, axis, move=ecu, sides=12) {
    const geo = new T.CylinderGeometry(r,r,depth,sides)
    if (axis === 'X') geo.rotateZ(Math.PI/2)
    else geo.rotateX(Math.PI/2)
    add(name,material,geo.translate(...p),move)
  }

  // Clearance to the transverse loom at X -825 and steering shaft at Z 394.
  const housing = 'Hybrid vehicle control ECU'
  block(housing,resin,[-746,963,281],[106,150,31],ecu,6)
  block('ECU cover seam',dark,[-746,963,292],[108,152,2],ecu,6)
  block('ECU cover flange',lip,[-746,963,295],[108,152,4],ecu,6)
  block('ECU raised cover',resin,[-748,963,299],[91,137,5],ecu,5)
  for (const y of [910,963,1016]) {
    block('ECU cover clip',lip,[-797,y,294],[7,11,12],ecu,1.5)
    block('ECU cover clip',dark,[-799,y,294],[4,6,6])
  }
  // Identification pad and printing relief, without a fictional serial number.
  block('ECU identification label',nylon,[-729,1006,301.8],[37,32,.7],ecu,1.5)
  for (const [i,w] of [29,16,24,21].entries())
    block('ECU label printing',lip,[-744+w/2,1017-i*4,302.25],[w,i===0?1.7:1,.25])
  for (let i=0;i<11;i++)
    block('ECU label printing',dark,[-743+i*2.7,996,302.25],[i%3 ? .9 : 1.7,6,.25])
  for (const y of [899,1027]) for (const x of [-782,-711])
    boss('ECU casing screw',zinc,[x,y,302],2.8,1.8,'Z',ecu,8)

  // Two stamped mounting ears. The upper one sits close to the case and
  // the long lower arm reaches out across the instrument-panel support.
  for (const [y,z] of [[1005,323],[911,359]]) {
    block('Hybrid ECU mounting bracket',zinc,[-783,y,303],[26,23,3],ecu,3)
    block('Hybrid ECU mounting bracket',zinc,[-772,y,(z+314)/2],[3,23,z-290])
    block('Bracket return lip',steel,[-776,y-10.5,(z+304)/2],[8,2,z-304])
    boss('Hybrid ECU mounting washer',steel,[-770,y,z],8,2,'X')
    boss('Hybrid ECU mounting nut',zinc,[-766,y,z],6,6,'X',ecu,6)
    boss('Mounting stud',steel,[-762.5,y,z],3,3,'X',ecu,10)
  }

  // A29, A31 and A30 follow the order in the terminal drawing, rotated
  // upright. A29 separates with the accelerator harness to expose the pins.
  for (const [connector,y] of [['A29',916],['A31',963],['A30',1010]]) {
    const move = connector === 'A29' ? loom : ecu
    const socket = 'Hybrid ECU socket '+connector, plug = 'Hybrid ECU connector '+connector
    block(socket,dark,[-692,y,281],[3,44,24])
    for (const s of [-1,1]) {
      block(socket,lip,[-685,y+s*21,281],[14,2,24])
      block(socket,lip,[-685,y,281+s*11],[14,40,2])
      block(plug,grey,[-670,y+s*19,281],[19,2,20],move,1)
      block('ECU connector lever',nylon,[-674,y+s*16,293],[21,4,4],move,1)
      boss('Lever pivot',grey,[-682,y+s*16,295],3.2,2,'Z',move)
    }
    block(plug,grey,[-681,y,281],[14,38,18],move,1)
    block(plug,nylon,[-668,y,281],[12,36,19],move,2)
    block('ECU connector lever',nylon,[-664,y,293],[5,34,4],move,1)
    block('ECU harness retainer',dark,[-661,y,281],[3,33,15],move)
    for (const h of [-12,-6,0,6,12])
      block('Harness retainer rib',grey,[-659,y+h,286],[2,2,4],move)
  }

  // The 48-way A29 recess has four rows. Give the 6 active terminals their
  // own service labels and fan the wires out to the corresponding cavities.
  const circuits = [
    [26,'VCP2',0x63bfe5], [25,'EPA2',0xe899b7], [38,'VPA2',0xb2b9c0],
    [24,'VCPA',0xd53532], [37,'EPA',0x2259bd], [36,'VPA',0x239853],
  ]
  const terminals = []
  for (const [row,count] of [12,10,13,13].entries()) {
    for (let col=0;col<count;col++) {
      const pin = terminals.length+1
      const y = 916+(6-col)*2.45, z = 281+(1.5-row)*3.1
      terminals.push([y,z])
      block('A29 terminal '+pin,brass,[-687,y,z],[8,.84,.84])
    }
  }
  // The first two controls continue the pedal plug straight upward. Hold
  // the wires parallel over the bend, then fan out across the last 26 mm.
  for (const [i,[pin,signal,color]] of circuits.entries()) {
    const [y,z] = terminals[pin-1]
    const d = (i-2.5)*2
    const route = [
      [-812,814,266+d],[-812,827,266+d],[-812,837,266+d],
      [-800,854,266+d],[-768,862,266+d],[-686,863,266+d],
      [-638,875,266+d],[-620,898,266+d],[-621,916,266+d],
      [-632,924+d*1.55,266+d],[-646,926+d*1.55,z],[-654,y,z],[-660,y,z],
    ]
    const curve = new T.CatmullRomCurve3(route.map(V))
    add('Accelerator loom '+signal+' to A29-'+pin,mat(color),
      new T.TubeGeometry(curve,56,.93,7,false),loom)
  }
  for (const x of [-752,-695]) {
    block('Pedal harness tape',dark,[x,863,266],[7,4.6,14],loom,1)
    block('Pedal harness tape seam',lip,[x,865.3,266],[3,.5,14],loom)
  }
}
