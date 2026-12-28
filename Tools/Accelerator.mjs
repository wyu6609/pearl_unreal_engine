// XA50 JPP 781622, millimetres. Reconstructed surfaces and sensor internals.
// In PearlMotion the follower at the bent rod end slides in the tread guide.
export function addAccelerator(T, parent) {
  const g = new T.Group()
  g.name = 'accelerator'
  g.scale.setScalar(.001)
  parent.add(g)
  const finish = (color,metalness=.03,roughness=.48) =>
    new T.MeshStandardMaterial({color,metalness,roughness})
  const shell=finish(0x323c45), rubber=finish(0x222a32,.01,.72), nylon=finish(0x53606b)
  const zinc=finish(0xb4bdc3,.7,.32), steel=finish(0x6d797f,.72,.35), gold=finish(0xd5a256,.67,.36)
  const pcb=finish(0x156452), magnet=finish(0x9f4d31,.38), ivory=finish(0xe1dcca)
  const base=[25,26,86], tread=[146,68,116], heelCap=[114,23,-45], caseOff=[-81,99,64]
  const rocker=[-25,98,167], face=[-79,105,255], card=[-82,107,211], plug=[-45,124,-18]
  const v=p=>new T.Vector3(...p)
  function add(name,mat,geo,p,offset) {
    const mesh=new T.Mesh(geo,mat)
    mesh.name=name
    mesh.position.copy(v(p))
    mesh.userData.offset=offset.map(x=>x*.001)
    g.add(mesh)
    return mesh
  }
  // Extruded obround profiles with a small moulded edge radius. Front is local +X.
  function mould(name,mat,p,[d,h,w],offset,r=0,tilt=0) {
    let geo
    if (r) {
      const f=new T.Shape(), a=w/2, b=h/2
      r=Math.min(r,a*.96,b*.96)
      f.moveTo(-a+r,-b)
      f.lineTo(a-r,-b); f.quadraticCurveTo(a,-b,a,-b+r)
      f.lineTo(a,b-r); f.quadraticCurveTo(a,b,a-r,b)
      f.lineTo(-a+r,b); f.quadraticCurveTo(-a,b,-a,b-r)
      f.lineTo(-a,-b+r); f.quadraticCurveTo(-a,-b,-a+r,-b)
      const edge=Math.min(.72,r*.34,d*.21)
      geo=new T.ExtrudeGeometry(f,{depth:d-2*edge,bevelSize:edge,bevelThickness:edge,bevelSegments:2,curveSegments:4})
        .translate(0,0,edge-d/2).rotateY(Math.PI/2)
    } else geo=new T.BoxGeometry(d,h,w)
    return add(name,mat,geo.rotateZ(tilt),p,offset)
  }
  function shaft(name,mat,a,b,r,offset,n=24,end=r) {
    const dir=v(b).sub(v(a))
    const geo=new T.CylinderGeometry(end,r,dir.length(),n)
    geo.applyQuaternion(new T.Quaternion().setFromUnitVectors(v([0,1,0]),dir.normalize()))
    add(name,mat,geo,v(a).lerp(v(b),.5).toArray(),offset)
  }
  function tube(name,mat,points,r,offset,segments=32) {
    const path=new T.CatmullRomCurve3(points.map(v))
    add(name,mat,new T.TubeGeometry(path,segments,r,10,false),[0,0,0],offset)
  }
  // Heel mount and separate pad 78118. Two bolts sit under four snap claws.
  for(const [name,mat,y,w,h,d,off] of [
    ['Floor gasket',rubber,443,110,54,3,base],
    ['Pedal base',shell,447,106,48,5,base],
    ['Heel cover pad',nylon,463,99,23,4,heelCap]])
    mould(name,mat,[-657,y,266],[d,h,w],off,7,Math.PI/2)
  mould('Locating claw',shell,[-670,437,266],[6,12,10],base,1)
  for(const s of [-1,1]){
    const z=266+s*40
    const bolt=[51,91,86+s*45]
    shaft('Base bolt shank',steel,[-661,438,z],[-661,453,z],3.5,bolt)
    shaft('Base bolt washer',zinc,[-661,450,z],[-661,452,z],8,bolt)
    shaft('Base bolt head',zinc,[-661,452,z],[-661,459,z],6.5,bolt,6)
    mould('Hinge cheek',shell,[-650,452,266+s*28],[19,12,6],base,2,.05)
    for(const t of [20,47]) mould('Heel cover claw',nylon,[-667,455,266+t*s],[4,13,4],heelCap)
  }
  shaft('Heel hinge',steel,[-650,454,232],[-650,454,300],4,base)
  shaft('Tread bushing',rubber,[-650,454,241],[-650,454,291],7,tread)
  const theta=.56
  const pt=(x,y,z=0)=>[-650+x*Math.cos(theta)-y*Math.sin(theta),454+x*Math.sin(theta)+y*Math.cos(theta),266+z]
  const pad=(name,m,x,y,z,d,h,w,r=0)=>mould('Tread '+name,m,pt(x,y,z),[d,h,w],tread,r,theta)
  pad('backing',shell,-1,89,0,12,178,56,7)
  pad('rubber',rubber,6,92,0,4,171,54,6)
  for(let i=-4;i<=4;i++)
    pad('vertical rib',nylon,9,91,i*5.6,2.6,125-Math.abs(i)*.7,3.4,1.35)
  for(let i=0;i<4;i++) for(const tip of [13+i*4.5,157+i*4.5])
    pad('end rib',nylon,8.75,tip,0,2.2,2.4,48,1)
  for(const s of [-1,1]) pad('side wall',shell,-8,75,s*24,4,132,3,1)
  for(const y of [25,48,71,94,115,159]) pad('bridge',nylon,-8,y,0,4,3,46,1)
  // Transverse roller enters an open-ended guide from the left side.
  pad('guide lip',nylon,-24,137,2,4,36,33,2)
  for(const y of [120,154]) pad('guide stop',nylon,-15,y,2,18,4,34,1)
  pad('guide bed',nylon,-9,137,2,3,30,33,1)
  const tip=pt(-16,133)
  shaft('Rocker follower',ivory,[tip[0],tip[1],254],[tip[0],tip[1],283],5.5,rocker)
  tube('Rocker bent rod',steel,[[-814,684,307],[-805,647,307],[-801,637,307],
    [-781,615,307],[-770,603,307],[tip[0]-6,tip[1]+6,307],[tip[0],tip[1],303],
    [tip[0],tip[1],295],[tip[0],tip[1],255]],4.5,rocker,54)
  shaft('Rocker neck',shell,[-828,716,307],[-805,647,307],13,rocker,20,7)
  shaft('Rocker ferrule',zinc,[-809,659,307],[-806,650,307],8,rocker)
  shaft('Rocker spindle',steel,[-828,716,242],[-828,716,317],6,rocker)
  shaft('Rocker eye',nylon,[-828,716,301],[-828,716,314],13,rocker)
  shaft('Rocker circlip',gold,[-828,716,314],[-828,716,316],9,rocker)

  // Three-stud sensor bracket, stepped nylon housing and removable outboard lid.
  const bracket=[-158,110,18]
  mould('Sensor back plate',steel,[-861,706,266],[5,115,64],bracket,12)
  for(const [y,z] of [[729,306],[748,237],[664,237]]){
    const off=[9,119,64+2*(z-266)]
    mould('Mount ear',nylon,[-853,y,z],[12,23,29],caseOff,10)
    shaft('Sensor stud',zinc,[-865,y,z],[-833,y,z],3,bracket)
    shaft('Sensor nut flange',zinc,[-847,y,z],[-845,y,z],8,off)
    shaft('Sensor nut',steel,[-845,y,z],[-838,y,z],6.5,off,6)
  }
  mould('Sensor housing',shell,[-838,712,264],[39,94,45],caseOff,8)
  mould('Sensor lower rib',nylon,[-836,668,264],[36,14,41],caseOff,3)
  for(const y of [680,691,702,713,724,735,746])
    mould('Housing web',nylon,[-817,y,265],[5,3,38],caseOff,1)
  const spindle=(name,mat,a,b,r,move)=>shaft(name,mat,[-828,716,a],[-828,716,b],r,move,48)
  spindle('Sensor bearing seat',nylon,240,272,33,caseOff)
  spindle('Rocker return drum',steel,271,281,22,rocker)
  spindle('Rocker magnetic rotor',gold,281,285,18,rocker)
  for(const s of [-1,1]){
    const arc=new T.TorusGeometry(14,3.1,10,24,Math.PI*.78).rotateZ(s*Math.PI/2-1.2)
    add('Rocker magnetic pole',s>0?magnet:zinc,arc,[-828,716,285],rocker)
  }
  tube('Return torsion spring',zinc,Array.from({length:102},(_,i)=>{
    const a=i*.235
    return [-828+25*Math.cos(a),716+25*Math.sin(a),273+.115*i]
  }),1.32,caseOff,130)
  // The circuit board stays still. Leave an open sector for viewing the rotor.
  mould('Hall circuit board',pcb,[-843,728,290],[15,55,2],card,3)
  for(const s of [-1,1]){
    const y=716+s*8
    mould('Hall sensor '+(s>0?'VPA':'VPA2'),rubber,[-840,y,292],[8,7,3],card,1)
    for(let i=-1;i<=1;i++){
      mould('Signal pad',gold,[-846,y+2*i,291.4],[5,1,.5],card)
      mould('Sensor lead',zinc,[-845,y+2*i,292],[3,1,1],card)
    }
    mould('Filter capacitor',ivory,[-844,y+5,292],[4,1.8,2],card)
  }
  spindle('Sensor cover lid',shell,294,300,34,face)
  spindle('Sensor cover boss',nylon,300,301,19,face)
  for(let i=0;i<8;i++){
    const a=i*Math.PI/4
    mould('Sensor cover rib',nylon,[-828+24*Math.cos(a),716+24*Math.sin(a),300],[14,2,2],face,0,a)
    if(i%2===1){
      const x=-828+28*Math.cos(a), y=716+28*Math.sin(a)
      shaft('Sensor cover screw',zinc,[x,y,300],[x,y,302],3,face,8)
    }
  }
  // A65 harness face, terminals 1..6. Both signal/return pairs go to A29.
  mould('Sensor receptacle',shell,[-824,757,266],[29,20,30],caseOff,4)
  mould('A65 plug',nylon,[-818,774,266],[22,23,28],plug,3)
  mould('A65 latch',ivory,[-806,773,266],[4,19,13],plug,1)
  mould('A65 seal',rubber,[-818,786,266],[18,5,21],plug,2)
  const circuits=[['VCP2',0x63bfe5],['EPA2',0xe899b7],['VPA2',0xb2b9c0],
                  ['VCPA',0xd53532],['EPA',0x2259bd],['VPA',0x239853]]
  for(const [i,[label,color]] of circuits.entries()){
    const z=266+(i-2.5)*2
    shaft('A65 pin '+(i+1),gold,[-818,763,z],[-818,777,z],.72,caseOff,8)
    tube('A65 '+label,finish(color),[[-818,787,z],[-818,795,z],[-812,807,z],[-812,814,z]],.93,plug,14)
  }
}
