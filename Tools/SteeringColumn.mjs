// RAV4 JPP, steering diagram 457472D. Dimensions illustrate the interfaces
// between the existing Pearl handwheel, bulkhead and steering gear in mm.
// Moving label prefixes and joint frames are shared with PearlMotion.cpp.
export function addSteeringColumn(T, parent) {
  const column = new T.Group()
  column.name = 'steering'
  column.scale.setScalar(0.001)
  parent.add(column)
  const material = (color, metalness, roughness) => new T.MeshStandardMaterial({color, metalness, roughness})
  const iron = material(0x646d79, .69, .36), satin = material(0xadb6bf, .78, .28)
  const zinc = material(0xa69b78, .72, .31), bright = material(0xd0d5da, .86, .24)
  const paint = material(0x303640, .36, .34), boot = material(0x191e27, .04, .67)
  const trim = material(0x282d35, .07, .51), orange = material(0xd09128, .16, .39)
  const v = (...p) => new T.Vector3(...p)
  const shift = (p, direction, d) => p.clone().addScaledVector(direction, d)
  const normal = (a, b) => a.clone().cross(b).normalize()
  const span = (a, b) => a.clone().sub(b).normalize()
  const up = v(0,1,0), side = v(0,0,1), angle = .305
  const hub = v(-500,1045,394), U = v(Math.cos(angle), Math.sin(angle), 0)
  const at = d => shift(hub, U, -d)
  const top = at(306), bottom = v(-1101,544,358), input = v(-1132,435,346)
  const M = span(top, bottom), D = span(bottom, input)
  const down = d => shift(top, M, -d)
  const upper = [-120,560,240], middle = [-62,244,138], lower = [165,-648,0]
  const wheelSide = [-140,710,385], mount = [-110,720,265]

  function add(name, mat, geometry, p, move, rotation) {
    const mesh = new T.Mesh(geometry, mat)
    mesh.name = name
    mesh.position.copy(p)
    mesh.userData.offset = move.map(n => n / 1000)
    if (rotation) mesh.quaternion.copy(rotation)
    column.add(mesh)
    return mesh
  }
  function rod(name, mat, a, b, r, move, segments = 24, rEnd = r) {
    const rotation = new T.Quaternion().setFromUnitVectors(up, span(b,a))
    const g = new T.CylinderGeometry(rEnd, r, a.distanceTo(b), segments)
    add(name, mat, g, a.clone().lerp(b,.5), move, rotation)
  }
  function pin(name, mat, p, axis, a, b, r, move, segments) {
    rod(name, mat, shift(p,axis,a), shift(p,axis,b), r, move, segments)
  }
  function block(name, mat, p, sizes, move, tilt = angle) {
    add(name, mat, new T.BoxGeometry(...sizes), p, move).rotation.z = tilt
  }
  // A closed cross section leaves a real opening through each annular part.
  function turn(name, mat, center, axis, profile, move, count = 72) {
    const g = new T.LatheGeometry([...profile, profile[0]].map(p => new T.Vector2(...p)), count)
    add(name, mat, g, center, move, new T.Quaternion().setFromUnitVectors(up,axis))
  }
  function sleeve(name, mat, p, axis, a, b, r, bore, move) {
    turn(name, mat, p, axis, [[bore,a],[r,a],[r,b],[bore,b]], move)
  }
  const depth = U.clone().negate()

  // The original wheel consists of an open airbag shell and spoke surfaces.
  // Back the wheel with its mounting cup, tapering down to the splined column.
  turn('Steering input hub', paint, hub, depth, [[12,-15],[65,-15],[70,-11],[70,11],
    [64,18],[34,21],[24,30],[24,37],[12,37]], upper, 48)
  rod('Steering input shaft', satin, at(-16), at(274), 12, upper, 32)
  for (let j=0; j<22; j++) {
    const a=j*Math.PI/11
    const delta=v(-U.y*Math.sin(a)*12.4,U.x*Math.sin(a)*12.4,Math.cos(a)*12.4)
    rod('Steering input spline', zinc, at(22).add(delta), at(53).add(delta), 1.15, upper, 6)
  }
  sleeve('Column shell spiral cable', boot, hub, depth, 41,74,64,24,wheelSide)
  sleeve('Column shell steering angle sensor', paint, hub, depth, 74,84,57,24,wheelSide)
  block('Spiral cable connector', orange, at(61).add(v(14,-64,0)), [21,18,28], wheelSide)
  sleeve('Column shell upper jacket', paint, hub, depth, 85,200,32,25,upper)
  sleeve('Column shell telescopic tube', iron, hub, depth, 190,268,24,14,upper)
  for (const d of [87,106,184,202,256,263])
    sleeve('Jacket ferrule', satin, hub, depth, d,d+5,d<200?34:26,d<200?32:24,upper)
  sleeve('Upper shaft bearing', iron, hub, depth, 82,94,25,12,upper)

  // Split mouldings 45286B / 45287. Hollow half shells with separate return
  // flanges. The original stalks project through their side openings.
  for (const s of [-1,1]) {
    const move = [-112,625+s*180,350]
    const label = 'Column shell ' + (s > 0 ? 'upper shroud' : 'lower shroud')
    const path = [[66,38],[69,38],[72,46],[75,69],[77,138],[75,168],
      [70,195],[67,215],[63,215],[66,194],[71,166],[73,138],[71,69],[68,46]]
    const half = new T.LatheGeometry([...path, path[0]].map(p => new T.Vector2(...p)), 36,
      (s>0 ? 0 : Math.PI) + .013, Math.PI - .026)
    // Local Y is depth, local Z lateral and local X points up the dash.
    const rotation = new T.Quaternion().setFromUnitVectors(up,depth)
    add(label, trim, half, hub, move, rotation)
    for (const flank of [-1,1]) {
      const lip = at(140).add(v(0,s*2,flank*73))
      block('Column shell seam lip', boot, lip, [95,2,4], move)
    }
  }
  for (const [d,z] of [[113,41],[113,-41],[182,0]]) {
    const p = at(d).add(v(0,0,z)), vertical = normal(side,U)
    const h = Math.sqrt(75**2-z**2)
    pin('Column shell shroud screw', paint,p,vertical,-h-4,-h+13,2.6,[-112,402,350])
    pin('Column shell screw head', iron,p,vertical,-h-5,-h,5,[-112,402,350],8)
  }

  // Support 45250. The clamp 45238 is separate from both pinch bolts on 45220.
  const pivot = at(217)
  for (const s of [-1,1]) {
    const p=pivot.clone().add(v(-10,27,s*31))
    block('Tilt bracket',iron,p,[65,66,5],upper)
    block('Column cradle',satin,p.clone().add(v(-8,34,s*14)),[67,5,35],upper)
    const stud=p.clone().add(v(-10,25,s*15))
    pin('Column mounting stud',zinc,stud,up,-13,23,5,upper,12)
    pin('Column mounting nut',satin,stud,up,-9,0,9,mount,6)
    pin('Column support washer',iron,stud,up,0,3,11,mount)
  }
  pin('Column cross bolt',zinc,pivot,side,-42,43,7,upper)
  pin('Column cross bolt head',satin,pivot,side,-48,-39,12,upper,6)
  sleeve('Column bolt clamp',iron,pivot,side,34,40,12,7,upper)
  rod('Tilt lock lever',boot,shift(pivot,side,36),at(184).add(v(0,-75,34)),7,upper)
  block('Tilt grip',boot,at(178).add(v(0,-78,35)),[51,12,24],upper)

  // One sliding intermediate shaft. Its two yokes remain coaxial even though
  // the handwheel and steering gear have different working angles.
  const length = top.distanceTo(bottom)
  rod('Intermediate inner shaft', bright, down(30),down(323),11.8,middle)
  sleeve('Intermediate sliding sleeve', iron, bottom,M,30,length-254,16.5,12,middle)
  for (const d of [254,267,length-48])
    sleeve('Intermediate sleeve collar',satin,down(d),M,-3,3,18.5,16.5,middle)
  for (let i=0; i<12; i++) {
    const a = i*Math.PI/6, lateral=normal(M,up)
    const delta=lateral.clone().multiplyScalar(Math.cos(a)*11.6)
      .addScaledVector(normal(M,lateral),Math.sin(a)*11.6)
    rod('Intermediate slide spline',satin,down(230).add(delta),down(254).add(delta),1,middle,6)
  }
  rod('Pinion yoke coupling',iron,input,shift(bottom,D,-30),12,lower)
  sleeve('Pinion yoke ferrule',zinc,input,D,2,20,15,12,lower)

  function fork(label,p,d,trunnion,move,pinch) {
    const atFork = x => shift(p,d,x)
    const yoke = label === 'Pinion yoke' ? label : label + ' yoke'
    rod(yoke+' base',iron,atFork(19),atFork(33),20,move,24,15)
    for (const sign of [-1,1]) {
      const q = shift(p,trunnion,sign*19)
      rod(yoke+' ear',iron,q,shift(atFork(25),trunnion,sign*14),8,move,16,9)
      pin(label+' bearing eye',iron,q,trunnion,-4,4,11,move)
      pin(label+' needle cap',satin,q,trunnion,-5,5,8,move)
    }
    if (!pinch) return
    sleeve(label+' split collar',iron,p,d,31,51,16,11,move)
    const bolt = shift(atFork(41), normal(d,trunnion),14)
    pin(label+' pinch seat',iron,bolt,trunnion,-14,14,7.2,move)
    pin(label+' pinch bolt',zinc,bolt,trunnion,-18,18,4.7,move,12)
    pin(label+' pinch head',satin,bolt,trunnion,-20,-14,8,move,6)
  }
  function joint(name,p,from,to,drive,driven,moveIn,moveOut,move) {
    // The first journal lies along the common normal. The second is
    // perpendicular to it and the downstream shaft, defining the rest frame.
    const a = normal(from,to), b = normal(to,a)
    fork(drive,p,from,a,moveIn,name==='Upper')
    fork(driven,p,to.clone().negate(),b,moveOut,name==='Lower')
    pin(name+' cross trunnion',zinc,p,a,-21,21,6,move)
    pin(name+' cross pivot',satin,p,b,-21,21,6,move)
    add(name+' cross centre',iron,new T.SphereGeometry(10,18,12),p,move)
  }
  joint('Upper',top,U,M,'Steering input','Intermediate',upper,middle,[-90,400,185])
  joint('Lower',bottom,M,D,'Intermediate','Pinion yoke',middle,lower,[60,-183,76])

  // 45025D bulkhead seal, three lugs and spring ring. Sweep the three-lobed
  // contour to make the separate, tapered 45253 cover open at both ends.
  const base = down(208), seal = [-196,128,328], cover = [-100,398,448]
  const u = normal(M,side), w = normal(M,u)
  const radial = (a,r,h) => shift(base,M,h).addScaledVector(u,r*Math.cos(a)).addScaledVector(w,r*Math.sin(a))
  function lobed(name,mat,profile,move) {
    const points=[],indices=[], steps=72
    for(const [r,h,amplitude] of profile) {
      for(let i=0;i<steps;i++) {
        const a=2*Math.PI*i/steps
        points.push(...radial(a,r+amplitude*Math.cos(3*a),h).toArray())
      }
    }
    for(let j=0;j<profile.length;j++) for(let i=0;i<steps;i++) {
      const k=(j+1)%profile.length, t=(i+1)%steps
      const a=j*steps+i, b=j*steps+t, c=k*steps+t, d=k*steps+i
      indices.push(a,b,c,a,c,d)
    }
    const g=new T.BufferGeometry()
    g.setAttribute('position',new T.Float32BufferAttribute(points,3))
    g.setIndex(indices)
    g.computeVertexNormals()
    add(name,mat,g,v(0,0,0),move)
  }
  lobed('Column seal flange',paint,[[32,-4,0],[49,-4,11],[51,-2,11],[51,2,11],
    [49,4,11],[32,4,0]],seal)
  turn('Floor cover rubber seal',boot,base,M,[[14,-24],[24,-24],[28,-17],[29,-8],
    [36,-5],[37,4],[41,9],[41,12],[30,16],[35,22],[35,26],[24,30],[24,36],
    [19,40],[14,40]],seal)
  add('Seal spring ring',bright,new T.TorusGeometry(35,1.7,10,48),shift(base,M,24),
    [-160,206,339],new T.Quaternion().setFromUnitVectors(side,M))
  for(let i=0;i<3;i++) {
    const p=radial(i*Math.PI*2/3,51,0)
    pin('Column seal mounting bolt',zinc,p,M,-19,6,4.5,seal,12)
    pin('Column seal washer',satin,p,M,4,6,9,seal)
    pin('Column seal bolt head',zinc,p,M,6,13,7,seal,6)
  }
  lobed('Floor cover triangular shield',trim,[[51,14,10],[55,14,10],[55,20,10],
    [42,54,6],[28,75,3],[25,80,1],[19,80,0],[19,76,0],[25,72,2],[39,52,6],[51,20,10]],cover)
  const clip=radial(0,63,24)
  pin('Floor cover retainer',boot,clip,u,-6,4,5,cover)
  pin('Floor cover clip head',paint,clip,u,4,7,8,cover)
}
