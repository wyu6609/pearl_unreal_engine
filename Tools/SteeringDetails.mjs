// Source coordinates in mm, X rearward, Y up, Z toward driver. The wheel,
// rack, intermediate shaft and tie rods are original Pearl Garage geometry.
// These pieces join their measured endpoints, not production machining data.
export function addSteeringDetails(T, parent) {
  const g = new T.Group()
  g.name = 'steering'
  g.scale.setScalar(0.001)
  parent.add(g)
  const mat = (color, metalness=.58, roughness=.34) => new T.MeshStandardMaterial({color, metalness, roughness})
  const iron=mat(0x636d76), silver=mat(0xc6c9c8,.8), zinc=mat(0xa69b78,.72)
  const paint=mat(0x303640,.32), boot=mat(0x151921,.03,.68), orange=mat(0xd09128,.16)
  const vec=(...a)=>new T.Vector3(...a), up=vec(0,1,0)
  const hub=vec(-500,1045,394), axis=vec(Math.cos(.305),Math.sin(.305),0)
  const at=d=>hub.clone().addScaledVector(axis,-d)
  const joint=vec(-933,811,397), cross=at(306)
  function part(name,material,geo,p,offset) {
    const mesh = new T.Mesh(geo,material)
    mesh.position.copy(p)
    mesh.name=name
    mesh.userData.offset = offset.map(q=>q*.001)
    g.add(mesh)
    return mesh
  }
  const column=[-120,560,240], wheelSide=[-140,710,385], housing=[165,-648,0]
  function rod(n,m,a,b,r,off=column,k=24,top=r) {
    const dir=b.clone().sub(a)
    const o=part(n,m,new T.CylinderGeometry(top,r,dir.length(),k),a.clone().lerp(b,.5),off)
    o.quaternion.setFromUnitVectors(up,dir.normalize())
    return o
  }
  const barrel=(n,m,d0,d1,r,off=column,k=32)=>rod(n,m,at(d0),at(d1),r,off,k)
  const block=(n,m,p,l,h,d,off,angle=0)=>{
    const o=part(n,m,new T.BoxGeometry(l,h,d),p,off)
    o.rotation.z=angle
    return o
  }
  barrel('Steering input shaft',silver,20,293,12)
  barrel('Column shell upper jacket',paint,85,200,32,[-115,626,400])
  barrel('Column shell telescopic tube',iron,190,268,24,[-90,450,265])
  for (const d of [87,106,184,202,256,266])
    barrel('Jacket ferrule',silver,d,d+5,d<200?34:26)
  barrel('Column shell spiral cable',boot,41,74,64,wheelSide,56)
  barrel('Column shell steering angle sensor',paint,74,84,57,wheelSide,56)
  for(let j=0;j<22;j++) {
    const a=j*Math.PI/11
    const delta=vec(-Math.sin(.305)*Math.sin(a)*18,Math.cos(.305)*Math.sin(a)*18,Math.cos(a)*18)
    rod('Steering input spline',zinc,at(28).add(delta),at(50).add(delta),1.8,column,6)
  }
  for(const sign of [-1,1]){
    const p=at(217).add(vec(-10,27,sign*31))
    block('Tilt bracket',iron,p,65,66,5,column,.305)
    block('Column cradle',silver,p.clone().add(vec(-8,34,sign*14)),67,5,35,column,.305)
    const pin=p.clone().add(vec(-10,25,sign*15))
    rod('Column mounting bolt',zinc,pin,pin.clone().add(vec(0,23,0)),5,column,12)
    rod('Column mounting nut',silver,pin,pin.clone().add(vec(0,8,0)),9,column,6)
  }
  const pin=at(217)
  rod('Tilt pivot',zinc,pin.clone().add(vec(0,0,-38)),pin.clone().add(vec(0,0,38)),7)
  rod('Tilt lock lever',boot,pin.clone().add(vec(0,0,36)),at(184).add(vec(0,-75,34)),7)
  block('Tilt grip',boot,at(178).add(vec(0,-78,35)),51,12,24,column,.305)
  block('Spiral cable connector',orange,at(61).add(vec(14,-64,0)),21,18,28,wheelSide,.305)
  const shaft=cross.clone().sub(joint).normalize()
  rod('Upper intermediate shaft',silver,joint,cross,12,[-62,324,156])
  rod('Collapsible sleeve',iron,joint.clone().addScaledVector(shaft,30),cross.clone().addScaledVector(shaft,-51),16,[-62,324,156])
  for (const [p,d,off] of [[cross,axis,column],[joint,shaft,[-50,190,110]],[vec(-1101,544,358),shaft,[95,-194,64]]]) {
    for (const sign of [-1,1]) {
      const a=p.clone().addScaledVector(d,12*sign)
      const b=p.clone().addScaledVector(d,29*sign)
      rod('Universal joint yoke',iron,a,b,20,off,18,17)
      for (const s of [-1,1]) {
        const leg=sign===1?vec(0,0,14*s):vec(-d.y*14*s,d.x*14*s,0)
        rod('Forged yoke ear',iron,p.clone().add(leg),b.clone().add(leg),6,off,12)
      }
    }
    rod('Cross trunnion',zinc,p.clone().add(vec(0,0,-23)),p.clone().add(vec(0,0,23)),9,off,20)
    rod('Cross pivot',silver,p.clone().add(vec(d.y*23,-d.x*23,0)),p.clone().add(vec(-d.y*23,d.x*23,0)),8,off)
  }
  const rp=z=>vec(-1160,365,z)
  rod('Rack bar',silver,rp(-367),rp(367),13,housing)
  for(let i=0;i<26;i++) block('Rack tooth',zinc,rp(184+i*6).add(vec(-13,0,0)),7,16,3.5,housing)
  const pp=vec(-1188,365,319), pdir=vec(.313,.944,.105).normalize()
  rod('Steering pinion',zinc,pp.clone().addScaledVector(pdir,-18),pp.clone().addScaledVector(pdir,31),13,housing)
  for(let i=0;i<14;i++){
    const off=vec(13*Math.sin(i*Math.PI/7),0,13*Math.cos(i*Math.PI/7))
    rod('Pinion tooth',silver,pp.clone().add(off).addScaledVector(pdir,-13),pp.clone().add(off).addScaledVector(pdir,15),2.7,housing,6)
  }
  rod('Pinion input',iron,pp.clone().addScaledVector(pdir,24),vec(-1132,435,346),10,housing)
  const eps=z=>vec(-1096,369,z)
  rod('Assist motor shaft',silver,eps(-203),eps(116),10,housing)
  rod('Assist motor rotor',iron,eps(-157),eps(40),29,housing)
  for(let i=0;i<14;i++){
    const dv=vec(39*Math.cos(i*Math.PI/7),39*Math.sin(i*Math.PI/7),0)
    rod('Assist stator winding',matCopper(),eps(-168).add(dv),eps(53).add(dv),7,housing,10)
  }
  function matCopper(){ return mat(0xc07540,.74,.24) }
  for (const z of [-204,-191,65,74]) rod('Assist motor end seal',paint,eps(z),eps(z+5),53,housing)
  for(const sign of [-1,1]){
    const p=rp(sign*285)
    rod('Rack mount isolator',boot,p.clone().add(vec(0,0,-15)),p.clone().add(vec(0,0,15)),38,housing)
    rod('Rack mounting band',iron,p.clone().add(vec(0,0,-10)),p.clone().add(vec(0,0,10)),40,housing)
    for(const dx of [-47,47]) {
      const foot=p.clone().add(vec(dx,-22,0))
      block('Rack mounting ear',iron,foot,37,15,26,housing)
      rod('Bracket flange bolt',zinc,foot,foot.clone().add(vec(0,17,0)),8,housing,6)
    }
  }
}
