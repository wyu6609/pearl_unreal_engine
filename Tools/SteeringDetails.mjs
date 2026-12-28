// Pearl coordinates in mm. The factory rack, forks and sleeves are reconstructed
// around the Garage steering arm and inner tie rod ends. See SteeringColumn.mjs.
export function addSteeringDetails(T, parent) {
  const g = new T.Group()
  g.name = 'steering'
  g.scale.setScalar(0.001)
  parent.add(g)
  const mat = (color, metalness=.58, roughness=.34) => new T.MeshStandardMaterial({color, metalness, roughness})
  const iron=mat(0x636d76), silver=mat(0xc6c9c8,.8), zinc=mat(0xa69b78,.72)
  const paint=mat(0x303640,.32), boot=mat(0x151921,.03,.68)
  const vec=(...a)=>new T.Vector3(...a), up=vec(0,1,0)
  function part(name,material,geo,p,offset) {
    const mesh = new T.Mesh(geo,material)
    mesh.position.copy(p)
    mesh.name=name
    mesh.userData.offset = offset.map(q=>q*.001)
    g.add(mesh)
    return mesh
  }
  const housing=[165,-648,0]
  function rod(n,m,a,b,r,off=housing,k=24,top=r) {
    const dir=b.clone().sub(a)
    const o=part(n,m,new T.CylinderGeometry(top,r,dir.length(),k),a.clone().lerp(b,.5),off)
    o.quaternion.setFromUnitVectors(up,dir.normalize())
    return o
  }
  const block=(n,m,p,l,h,d,off,angle=0)=>{
    const o=part(n,m,new T.BoxGeometry(l,h,d),p,off)
    o.rotation.z=angle
    return o
  }
  // JPP AXAL54, steering gear 44250. Layout follows Toyota EPC 457983A.
  // External service parts are separate. Internal gear profiles and the
  // assist drive are illustrative, sized to Pearl's original hard points.
  const rp = z => vec(-1160, 365, z)
  const eps = z => vec(-1096, 425, z)
  const lateral = vec(0, 0, 1)
  const casing = [226, -749, 0], motor = [314, -735, 0]
  const cast = mat(0x99a1a7, .52, .42), alloy = mat(0xb6bec2, .68, .32)
  const copper = mat(0xb76a36, .74, .28), spring = mat(0x777b71, .78, .29)
  const profile2D = points => points.map(([a,b]) => new T.Vector2(a,b))
  // Radius, axial station. Close each cross section to leave the bore open.
  function turn(name, material, origin, axis, profile, offset, segments=28) {
    const points = profile2D([...profile, profile[0]])
    let geometry = new T.LatheGeometry(points, segments)
    if (segments === 6) {
      geometry = geometry.toNonIndexed()
      geometry.computeVertexNormals()
    } else {
      // Give the two adjacent faces equal weight. Otherwise a long wall
      // overwhelms the short return on a rolled lip or the end of a rib.
      const tangents = points.slice(1).map((p,i) => p.clone().sub(points[i]).normalize())
      for (let j=0; j<points.length; ++j) {
        const a = tangents[j-1] ?? tangents[0], b = tangents[j] ?? a
        const t = a.clone().add(b).normalize()
        for (let i=0; i<=segments; ++i) {
          const phi = 2*Math.PI*i/segments
          geometry.attributes.normal.setXYZ(i*points.length+j, t.y*Math.sin(phi), -t.x, t.y*Math.cos(phi))
        }
      }
    }
    const mesh = part(name, material, geometry, origin, offset)
    mesh.quaternion.setFromUnitVectors(up, axis)
    return mesh
  }
  function extrude(points, depth, bevel=0) {
    const shape = new T.Shape(profile2D(points))
    return new T.ExtrudeGeometry(shape, {depth, bevelEnabled: bevel > 0,
      bevelSize: bevel, bevelThickness: bevel, bevelSegments: 1})
  }
  function wire(name, material, points, radius, offset, closed=false) {
    const path = new T.CatmullRomCurve3(points, closed)
    part(name, material, new T.TubeGeometry(path, points.length*3, radius, 7, closed), vec(), offset)
  }

  turn('Steering rack', cast, rp(0), lateral, [
    [18,-336],[28,-336],[30,-334],[30,-319],[32,-317],[32,-244],[30,-238],
    [30,-108],[27,-95],[25,-86],[25,187],[28,202],[30,206],[30,293],
    [34,297],[34,322],[30,326],[30,334],[28,336],[18,336]
  ], casing, 36)
  for (const dy of [-17,17])
    block('Rack shell casting rib', cast, rp(50).add(vec(-19,dy,0)), 6, 5, 326, casing)
  rod('Rack bar', silver, rp(-367), rp(367), 13, housing)
  const tooth = extrude([[-10,-2.45],[-16,-1.1],[-16,1.1],[-10,2.45]], 13, .2)
    .rotateX(-Math.PI/2).translate(0,-6.5,0)
  for (let i=0; i<26; ++i) part('Rack tooth', zinc, tooth, rp(184+i*6), housing)

  const pp = vec(-1188,365,319), pdir = vec(.313,.944,.105).normalize()
  const pinion = h => pp.clone().addScaledVector(pdir,h)
  rod('Steering pinion', zinc, pinion(-18), pinion(31), 12, housing)
  const pinionTooth = extrude([[11.3,-2],[15.5,-1],[15.5,1],[11.3,2]], 21, .18)
  for (let i=0; i<14; ++i) {
    const mesh = part('Pinion tooth', silver, pinionTooth, pinion(-10.5), housing)
    mesh.quaternion.setFromUnitVectors(lateral, pdir)
    mesh.rotateZ(i*Math.PI/7)
  }
  const input = vec(-1132,435,346), inputAxis = input.clone().sub(pinion(24)).normalize()
  rod('Pinion input', iron, pinion(24), input, 10, housing)
  turn('Rack shell pinion tower', cast, pp, pdir, [
    [17,-27],[23,-27],[28,-21],[28,7],[31,9],[31,13],[27,15],[23,30],[17,30]
  ], casing)
  turn('Rack shell torque sensor', paint, pinion(24), inputAxis,
    [[11,0],[22,0],[24,3],[24,19],[21,22],[21,28],[11,28]], casing)
  turn('Rack shell input seal', boot, pinion(24), inputAxis,
    [[10,28],[19,28],[18,30],[14,32],[14,36],[10,36]], casing)
  for (const h of [-18,18])
    turn('Pinion bearing', silver, pp, pdir, [[12,h-4],[17,h-4],[17,h+4],[12,h+4]], housing)

  // Four through bolts enter the casting from below. Each top flange and
  // locknut separates from its sleeve, leaving a visible through-hole.
  for (const [x,z] of [[-1222,-211],[-1087,-57],[-1219,228],[-1090,275]]) {
    const foot = y => vec(x,y,z)
    const lower = [226,-882,0], upper = [226,-675,0]
    const side = Math.sign(x+1160)
    const root = rp(z).add(vec(side*19,-6,0))
    const boss = foot(347).add(vec(-side*15,0,0))
    rod('Rack shell mounting web', cast, root, boss, 20, casing, 16, 14)
    rod('Rack shell casting gusset', cast, root.clone().add(vec(0,20,0)),
      boss.clone().add(vec(0,8,0)), 6, casing, 8)
    turn('Rack mounting ear', cast, foot(0), up, [
      [15,325],[22,325],[23,329],[20,333],[20,362],[22,365],[22,369],[15,369]
    ], casing)
    turn('Rack mount isolator', boot, foot(0), up,
      [[9,324],[15,324],[15,368],[17,369],[17,371],[9,371]], casing)
    turn('Rack mount sleeve', silver, foot(0), up, [[6,324],[9,324],[9,371],[6,371]], casing)
    rod('Rack lower mounting bolt', zinc, foot(261), foot(387), 6, lower, 14)
    rod('Rack seat washer', iron, foot(262), foot(265), 15, lower)
    rod('Rack bolt head', zinc, foot(253), foot(262), 11.2, lower, 6)
    turn('Rack upper flange washer', silver, foot(0), up,
      [[6,371],[15,371],[15,373],[11,376],[6,376]], upper)
    turn('Rack upper locknut', zinc, foot(0), up,
      [[6,375],[11.2,375],[11.2,382],[10,384],[6,384]], upper, 6)
  }

  // The RH motor sits above and behind the tube. Its axis is parallel to
  // the rack. The removable end cover bridges both shaft centres.
  turn('Electric steering assist', alloy, eps(0), lateral, [
    [46,-273],[54,-273],[54,-265],[51,-262],[51,-99],[53,-96],
    [53,-88],[48,-82],[44,-78],[11,-78],[11,-85],[46,-90]
  ], motor, 40)
  for (const z of [-258,-245,-111,-102])
    turn('Cooling fin', cast, eps(0), lateral, [[51,z],[54,z],[54,z+2],[51,z+4]], motor)
  for (const z of [-268,-91])
    turn('Rack shell motor end seal', paint, eps(0), lateral,
      [[50,z],[54.5,z],[54.5,z+3],[50,z+3]], motor)
  rod('Assist motor shaft', silver, eps(-311), eps(-79), 10, housing)
  rod('Assist motor rotor', iron, eps(-249), eps(-103), 28.5, housing, 36)
  for (let i=0; i<12; ++i) {
    const a = i*Math.PI/6
    const radial = vec(Math.cos(a), Math.sin(a), 0)
    const tangent = vec(-radial.y, radial.x, 0)
    const pole = (z,t) => eps(z).addScaledVector(radial,38).addScaledVector(tangent,t)
    wire('Assist stator winding', copper, [
      pole(-103,-6),pole(-245,-6),pole(-253,-5),pole(-256,0),pole(-253,5),
      pole(-245,6),pole(-103,6),pole(-95,5),pole(-92,0),pole(-95,-5)
    ], 3.5, housing, true)
    block('Assist motor rotor', silver, eps(-176).addScaledVector(radial,28), 3, 11, 140, housing, a)
  }
  block('Rack shell assist connector', paint, eps(-135).add(vec(49,7,0)), 29, 26, 45, motor)
  block('Rack shell assist socket', boot, eps(-135).add(vec(64,7,0)), 3, 21, 38, motor)
  for (const dz of [-12,-4,4,12])
    block('Rack shell socket terminal', zinc, eps(-135+dz).add(vec(66,7,0)), 3, 7, 2, motor)

  const centres = eps(0).sub(rp(0)), span = centres.length()
  const slope = Math.atan2(centres.y, centres.x)
  const cover = new T.Shape()
  cover.absarc(span,0,52,-Math.PI/2,Math.PI/2,false)
  cover.absarc(0,0,43,Math.PI/2,3*Math.PI/2,false)
  const bore = new T.Path()
  bore.absarc(0,0,33,0,Math.PI*2,true)
  cover.holes.push(bore)
  const cap = new T.ExtrudeGeometry(cover, {depth:43, curveSegments:16,
    bevelSize:2, bevelThickness:2, bevelSegments:2})
  const coverOffset = [226,-749,-73]
  part('Assist reduction housing', cast, cap.rotateZ(slope), rp(-318), coverOffset)
  for (const [p,r] of [[rp,43],[eps,52]]) {
    turn('Rack shell cover flange', alloy, p(0), lateral,
      [[r-9,-324],[r,-324],[r+2,-322],[r+2,-317],[r-9,-317]], coverOffset)
    for (const theta of [-1.25,0,1.25]) {
      const a = slope + theta + (p === rp ? Math.PI : 0)
      const dv = vec(Math.cos(a),Math.sin(a),0).multiplyScalar(r-3)
      rod('Rack shell cover boss', cast, p(-324).add(dv), p(-282).add(dv), 8, coverOffset, 12)
      rod('Rack shell cover screw', zinc, p(-330).add(dv), p(-324).add(dv), 5.8, coverOffset, 6)
    }
  }
  rod('Rack shell motor end cap', alloy, eps(-324), eps(-319), 28, coverOffset)
  rod('Assist motor rotor', zinc, eps(-307), eps(-284), 16, housing)
  turn('Assist ball nut', iron, rp(0), lateral, [[13,-309],[33,-309],[33,-282],[13,-282]], housing)
  // Open belt following the external tangents of unequal pulleys.
  const angle = Math.acos((33-16)/span)
  const loop = []
  for (const [d,r,start,end] of [[span,18,-angle,angle],[0,35,angle,Math.PI*2-angle]]) {
    for (let i=0; i<=18; ++i) {
      const a = start + (end-start)*i/18
      loop.push(vec(d+r*Math.cos(a),r*Math.sin(a),0))
    }
  }
  const belt = new T.Shape(loop.map(p => new T.Vector2(p.x,p.y)))
  const inner = loop.map((point,i) => {
    const c = vec(i < 19 ? span : 0,0,0)
    const v = point.clone().sub(c)
    return new T.Vector2(c.x+v.x*(1-2/v.length()),v.y*(1-2/v.length()))
  })
  belt.holes.push(new T.Path(inner.reverse()))
  const beltGeo = new T.ExtrudeGeometry(belt, {depth:21,bevelEnabled:false})
  part('Assist drive belt', boot, beltGeo.rotateZ(slope), rp(-306), housing)

  // 45319 pressed heat insulator. The folded section follows the motor and
  // lands on the rack tube. Two raised bosses carry the retaining screws.
  const shield = [215,-548,-42]
  const lip = [[-1193,400],[-1193,405],[-1189,405],[-1189,398],[-1162,398],
    [-1148,407],[-1147,440],[-1134,467],[-1113,482],[-1063,482],[-1052,473],
    [-1050,475],[-1062,485],[-1114,485],[-1136,469],[-1150,441],
    [-1151,409],[-1163,401],[-1186,401],[-1186,408],[-1196,408],[-1196,400]]
  part('Rack shell heat insulator 45319', alloy, extrude(lip,85,.5), vec(0,0,-233), shield)
  for (const [x,y,z] of [[-1174,401,-164],[-1084,485,-218]]) {
    const point = dy => vec(x,y+dy,z)
    const bolt = [215,-515,-42]
    rod('Rack shell shield boss', cast, point(-18), point(-3), 10, y>450 ? motor : casing, 16, 8)
    rod('Rack shell shield screw', zinc, point(-12), point(2), 3, bolt, 12)
    rod('Rack shell shield washer', silver, point(0), point(2), 8.5, bolt)
    rod('Rack shell shield hex head', zinc, point(2), point(7), 6, bolt, 6)
  }

  for (const sign of [-1,1]) {
    const outward = vec(0,0,sign)
    const atRack = d => rp(sign*d)
    const innerMove = [226,-749,144*sign], outerMove = [226,-749,237*sign]
    const bellows = [226,-642,110*sign], band = [226,-642,68*sign]
    const clip = [226,-642,150*sign]
    turn('Rack end inner socket', iron, rp(0), outward, [
      [13,341],[17,341],[21,346],[21,366],[19,372],[14,376],[11,376],[11,368],[13,367]
    ], innerMove)

    // 45535 / 45536. One continuous, hollow rubber wall between 336 and
    // 446 mm on each side. Runtime scales only this span about the fixed lip.
    const ribs = [[32,336]]
    for (let i=0; i<10; ++i) {
      const z = 336+i*11
      const r = 32-1.8*i
      ribs.push([r+5,z+3],[r+5.4,z+4.5],[r+5,z+6],[r-1.5,z+10],[r-1.8,z+11])
    }
    const wall = ribs.slice().reverse().map(([r,z]) => [r-1.7,z])
    turn('Steering rack boot fold', boot, rp(0), outward, [...ribs,...wall], bellows, 28)
    turn('Rack boot fixed cuff', boot, rp(0), outward, [
      [30,322],[35,322],[36,324],[36,326],[34,327],[34,333],[35,334],[33,336],[30,336]
    ], bellows)
    turn('Rack boot band 45535D', silver, rp(0), outward,
      [[34,327],[35.2,327],[35.2,333],[34,333]], band)
    block('Rack boot band buckle', silver, atRack(330).add(vec(36,0,0)),4,13,8,band)
    block('Rack boot band crimp', iron, atRack(330).add(vec(38,0,0)),1.5,7,5,band)
    turn('Rack end outer cuff', boot, rp(0), outward, [
      [11,446],[15,446],[16,448],[16,450],[14,451],[14,456],[16,457],[16,460],[14,462],[11,462]
    ], bellows)
    // Open wire clip with crossed tangs for spring pliers.
    const wirePoint = (x,y,z) => atRack(z).add(vec(x,y,0))
    const tangs = [wirePoint(-6,23,452),wirePoint(-4,17,452)]
    for (let i=0; i<=20; ++i) {
      const a = -.12 + (Math.PI*2+.24)*i/20
      tangs.push(wirePoint(15*Math.sin(a),15*Math.cos(a),452+i*.145))
    }
    tangs.push(wirePoint(4,17,455),wirePoint(6,23,455))
    wire('Rack end spring clip 45535B', spring, tangs, 1.3, clip)

    // The forged end drops below the arm. Its tapered stud passes up through
    // the arm at the original Pearl pivot, (-1203, 362, +/-648).
    for (let j=0; j<9; ++j)
      rod('Rack end adjuster thread', spring, atRack(504+2.6*j), atRack(505.3+2.6*j), 11.6, innerMove, 16)
    turn('Rack end locknut', zinc, rp(0), outward,
      [[11,528],[14,528],[16.6,530],[16.6,540],[14,542],[11,542]], innerMove, 6)
    const ball = y => vec(-1203,y,648*sign)
    const neck = new T.CatmullRomCurve3([atRack(542),atRack(570),
      vec(-1169,350,598*sign),vec(-1188,322,626*sign),ball(317)])
    const forged = new T.TubeGeometry(neck, 24, 14, 16)
    const pos = forged.getAttribute('position')
    for (let j=0; j<=24; ++j) {
      const p = neck.getPointAt(j/24)
      const radius = j<5 ? 15.5 : j<8 ? 15.5-(j-4)*1.5 : 11+Math.max(0,j-17)*.6
      for (let k=0; k<=16; ++k) {
        const index = j*17+k
        const v = vec().fromBufferAttribute(pos,index).sub(p).multiplyScalar(radius/14).add(p)
        pos.setXYZ(index,v.x,v.y,v.z)
      }
    }
    forged.computeVertexNormals()
    part('Tie rod end', iron, forged, vec(), outerMove)
    turn('Outer tie-rod joint', iron, ball(0), up, [
      [12,299],[18,299],[21,303],[21,326],[19,330],[11,330],[11,306],[12,304]
    ], outerMove)
    rod('Tie joint base cap', silver, ball(298), ball(301), 17, outerMove)
    rod('Tie joint ball stud', zinc, ball(314), ball(383), 10, outerMove, 18, 6.5)
    rod('Tie joint stud thread', silver, ball(383), ball(406), 6.5, outerMove, 16)
    turn('Tie joint dust seal', boot, ball(0), up, [
      [10,327],[18,327],[19,329],[21,332],[20,336],[16,339],[14,342],[9,342]
    ], outerMove)
    turn('Tie joint seal ring', spring, ball(0), up, [[18,328],[20,328],[20,330],[18,330]], outerMove)
    const nut = [226,-695,237*sign]
    turn('Tie joint castle nut 45046A', zinc, ball(0), up, [
      [6.5,383],[12.5,383],[12.5,391],[11,393],[6.5,393]
    ], nut, 6)
    for (let j=0; j<6; ++j) {
      const a = j*Math.PI/3
      const p = ball(396).add(vec(8.7*Math.cos(a),0,8.7*Math.sin(a)))
      block('Tie joint nut crown', zinc, p, 4.5, 6, 5, nut).rotation.y = -a
    }
    const cotter = [[6,404],[13,403],[14,399],[10,397],[-12,397],[-16,399],
      [-19,396],[-16,393],[-12,395],[11,395],[15,392],[15,385]]
    wire('Tie joint cotter pin', silver, cotter.map(([z,y]) => ball(y).add(vec(0,0,z*sign))),
      1, [226,-695,276*sign])
  }
}
