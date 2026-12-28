// Local, indexed Three coordinates in mm. Rebuild only recognized solids.
// Positive bevels cut inward. Keep the centreline and flat mating lands.
const add=(a,b,s=1)=>a.map((x,i)=>x+s*b[i])
const sub=(a,b)=>add(a,b,-1)
const dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
const cross=([x,y,z],[u,v,w])=>[y*w-z*v,z*u-x*w,x*v-y*u]
const norm=a=>Math.hypot(...a)
const unit=a=>a.map(x=>x/(norm(a)||1))
const point=(a,i)=>a.slice(3*i,3*i+3)
const axis=k=>[0,1,2].map(i=>+(i===k))
const key=p=>p.map(x=>Math.round(x*1000)).join(',')
const tau=2*Math.PI
const isCasting=/casting|cylinder block|housing|motor barrel|knuckle|case|crank web|bearing cap|counterweight|caliper/i
const isCover=/^(Power control unit cover|Battery ECU lower case|Transaxle end cover|Oil pump cover|Block end plate|Pump cover|Valve cover|Battery pack cover)$/
const important=/journal|crank|piston|valve|rotor|pulley|carrier|pinion|gear|shaft|hub|damper|cam lobe|case|drum|bearing|motor barrel|caliper/i

export function builder(features) {
  const positions=[],normals=[],indices=[]
  function vertex(p,n) {
    positions.push(...p)
    normals.push(...unit(n))
    return positions.length/3-1
  }
  function triangle(a,b,c) {
    const x=point(positions,a)
    const normal=cross(sub(point(positions,b),x),sub(point(positions,c),x))
    if (norm(normal)<1e-9) return
    if(dot(normal,add(point(normals,a),add(point(normals,b),point(normals,c))))<0)indices.push(a,c,b)
    else indices.push(a,b,c)
  }
  function quad(a,b,c,d) { triangle(a,b,c); triangle(c,d,a) }
  return {positions,normals,indices,features,vertex,triangle,quad}
}

// Work in the actual local orthogonal basis, including rotated copper bars.
// Six planes, twelve shoulder strips and eight spherical corner patches.
// Corners and shoulders share vertices, avoiding triangle soup and hard seams.
function box(part) {
  if(part.indices.length!==36)return null
  const corners=new Map(), axes=[]
  for(const i of part.indices) {
    const p=point(part.positions,i), n=point(part.normals,i)
    corners.set(key(p),p)
    if(!axes.some(e=>Math.abs(dot(e,n))>.99999))axes.push(n)
  }
  if(corners.size!==8 || axes.length!==3 || axes.some((a,i)=>Math.abs(dot(a,axes[(i+1)%3]))>1e-5))return null
  const pts=[...corners.values()]
  const center=pts.reduce((c,p)=>add(c,p,.125),[0,0,0])
  const half=axes.map(a=>Math.max(...pts.map(p=>dot(sub(p,center),a))))
  if(pts.some(p=>axes.some((a,i)=>Math.abs(Math.abs(dot(sub(p,center),a))-half[i])>.002)))return null
  // Leave a narrow reveal at the rim, retaining the original contact planes.
  const minor=half.indexOf(Math.min(...half))
  const reveal=isCover.test(part.name) && half.every(x=>x>1)
  if(reveal)for(let i=0;i<3;i++)if(i!==minor)half[i]-=.16
  const min=Math.min(...half)
  if(min<.08)return null
  const cast=isCasting.test(part.name)
  const width=Math.min(min*.29,cast?1.15:part.metal<.25?.48:.38)
  const fine=important.test(part.name)||cast||min>7
  const g=builder({roundedBoxes:1})
  if(reveal)g.features.coverReveals=1
  const v=new Map()
  // Nodes are integer offsets from the core box, projected onto its radius.
  const steps=fine?2:1
  function corner(sign,dir){
    const k=sign.join(',')+'|'+dir.join(',')
    if(v.has(k))return v.get(k)
    const d=unit(dir)
    let p=center,n=[0,0,0]
    for(let i=0;i<3;i++){
      p=add(p,axes[i],sign[i]*(half[i]-width+width*d[i]))
      n=add(n,axes[i],sign[i]*d[i])
    }
    v.set(k,g.vertex(p,n))
    return v.get(k)
  }
  for(let i=0;i<3;i++){
    const j=(i+1)%3,k=(i+2)%3
    function vector(a,b,c){const v=[];v[i]=a;v[j]=b;v[k]=c;return v}
    for(const a of [-1,1]){
      const face=(b,c)=>corner(vector(a,b,c),vector(steps,0,0))
      g.quad(face(-1,-1),face(1,-1),face(1,1),face(-1,1))
      for(const b of [-1,1]){
        const edge=(x,c)=>corner(vector(a,b,c),vector(steps-x,x,0))
        for(let x=0;x<steps;x++)
          g.quad(edge(x,-1),edge(x,1),edge(x+1,1),edge(x+1,-1))
        if(i!==0) continue
        for(const c of [-1,1]){
          const f=(x,y)=>corner([a,b,c],[steps-x-y,x,y])
          for(let x=0;x<steps;x++)for(let y=0;y<steps-x;y++){
            g.triangle(f(x,y),f(x+1,y),f(x,y+1))
            if(x+y+1<steps)g.triangle(f(x+1,y),f(x+1,y+1),f(x,y+1))
          }
        }
      }
    }
  }
  return g
}

// Recover the actual axis from the fan caps. Do not round hexagons,
// elliptical lobes, grouped meshes, odd sectors or tapered shafts.
function solidCylinder(part) {
  const sides=part.indices.length/12
  if(!Number.isInteger(sides)||sides<8||sides>128)return null
  const map=new Map()
  for(const i of part.indices) {
    const p=point(part.positions,i),k=key(p)
    const e=map.get(k)
    if(e)e.n++
    else map.set(k,{p,n:1})
  }
  if(map.size!==sides*2+2)return null
  const pts=[...map.values()]
  const caps=pts.filter(x=>x.n===sides)
  if(caps.length!==2)return null
  const [o,t]=caps.map(e=>e.p),h=norm(sub(t,o)),w=unit(sub(t,o))
  const rim=pts.filter(x=>x.n!==sides).map(x=>sub(x.p,o))
  let u=rim[0]
  u=add(u,w,-dot(u,w))
  const r=norm(u)
  if(h<.24||r<.35)return null
  u=unit(u)
  const v=cross(w,u)
  for(const p of rim){
    const a=dot(p,w)
    if(Math.min(Math.abs(a),Math.abs(h-a))>.002 || Math.abs(Math.hypot(dot(p,u),dot(p,v))-r)>.002)return null
    const theta=Math.atan2(dot(p,v),dot(p,u))*sides/tau
    if(Math.abs(theta-Math.round(theta))>.006)return null
  }
  return turn(part,o,w,u,v,h,r,0,sides)
}

// Closed shells have no fan centres. Require two complete coaxial circles
// at *each* end before replacing the section. Preserve the source bore.
function sleeve(part) {
  const sides=part.indices.length/24
  if(!Number.isInteger(sides)||sides<10||sides>128)return null
  const pts=new Map()
  for(const i of part.indices) {
    const p=point(part.positions,i)
    pts.set(key(p),p)
  }
  if(pts.size!==4*sides)return null
  const a=[...pts.values()]
  for(let k=0;k<3;k++){
    const z=[...new Set(a.map(p=>p[k]))].sort((x,y)=>x-y)
    if(z.length!==2 || z[1]-z[0]<.25)continue
    const w=axis(k),o=a.reduce((c,p)=>add(c,p,1/a.length),[0,0,0])
    o[k]=z[0]
    const rel=a.map(p=>add(sub(p,o),w,o[k]-p[k]))
    const radii=rel.map(norm)
    const ri=Math.min(...radii),ro=Math.max(...radii)
    if(ri<.2||ro-ri<.25||radii.some(r=>Math.min(r-ri,ro-r)>.002))continue
    const u=unit(rel[0]),v=cross(w,u)
    if(rel.some(p=>{
      const theta=Math.atan2(dot(p,v),dot(p,u))*sides/tau
      return Math.abs(theta-Math.round(theta))>.003
    }))continue
    return turn(part,o,w,u,v,z[1]-z[0],ro,ri,sides)
  }
  return null
}

function turn(part,o,w,u,v,length,r,inner,sides) {
  const cast=isCasting.test(part.name)
  const hero=important.test(part.name)
  const target=hero?(r>=40?100:r>=12?72:40):(r>=50?64:r>=15?40:r>=5?24:16)
  const count=Math.max(sides, Math.ceil(target/sides)*sides)
  const b=Math.min((r-inner)*.21,length*.18,cast?1.15:hero?.58:.275)
  const steps=hero && r>12 ? 3:1
  const g=builder({[inner?'boredProfiles':'turnedProfiles']:1})
  g.turningAxis=w.map(x=>+x.toFixed(7))
  const radial=Array.from({length:count},(_,i)=>add(u.map(x=>x*Math.cos(tau*i/count)),v,Math.sin(tau*i/count)))
  function ring(radius,z,nr,nz) {
    return radial.map(d=>g.vertex(add(add(o,w,z),d,radius),add(w.map(x=>x*nz),d,nr)))
  }
  function join(a,b) {
    for(let i=0;i<count;i++) {
      const j=(i+1)%count
      g.quad(a[i],a[j],b[j],b[i])
    }
  }
  function wall(r,sign){
    const ends=[]
    for(const side of [-1,1]){
      let last
      for(let j=0;j<=steps;j++){
        const angle=j*Math.PI/(2*steps)
        const z=b*(1-Math.cos(angle))
        const next=ring(r-sign*b*(1-Math.sin(angle)),side<0?z:length-z,sign*Math.sin(angle),side*Math.cos(angle))
        if(last)join(last,next)
        else ends.push(next)
        last=next
      }
      if(side<0)ends.push(last)
      else join(ends[1],last)
    }
    return [ends[0],ends[2]]
  }
  const reveal=isCover.test(part.name) && r-inner>2.5
  if(reveal)g.features.coverReveals=1
  const outer=wall(reveal?r-.16:r,1)
  if(inner){
    const bore=wall(inner,-1)
    for(let i=0;i<2;i++)join(outer[i],bore[i])
  } else for(let k=0;k<2;k++){
    // A shallow tool witness on exposed end lands. Retain flat centres,
    // the shoulder, and the original axial extents on both ends.
    if(r>5 && length>1 && /^(Carrier pin|Main journal|Wrist pin|Piston crown|MG[12] shaft|Countershaft|Crank pin)$/i.test(part.name)){
      const at=r-b-Math.min(1.3,r*.12)
      for(const [dr,depth,slope] of [[.14,0,0],[.065,.022,-.34],[0,.038,0],[-.065,.022,.34],[-.14,0,0]]){
        const next=ring(at+dr,k?length-depth:depth,slope,k?1:-1)
        join(outer[k],next)
        outer[k]=next
      }
      g.features.toolRings=(g.features.toolRings??0)+1
    }
    const center=g.vertex(add(o,w,k*length),w.map(x=>k?x:-x))
    for(let i=0;i<count;i++)g.triangle(center,outer[k][i],outer[k][(i+1)%count])
  }
  return g
}

// These two donor parts are elliptical cylinders with a fan centre per
// face. Inverse-transpose the normals when restoring the measured aspect.
function elliptic(part) {
  if(!/^(Crank counterweight|Cam lobe)$/.test(part.name) || part.indices.length!==192)return null
  const x=[],y=[]
  for(let i=0;i<part.positions.length;i+=3) {
    x.push(part.positions[i]); y.push(part.positions[i+1])
  }
  const cx=(Math.max(...x)+Math.min(...x))*.5
  const ratio=(Math.max(...x)-Math.min(...x))/(Math.max(...y)-Math.min(...y))
  if(!(ratio>.5 && ratio<2))return null
  const positions=part.positions.map((v,i)=>i%3===0?cx+(v-cx)/ratio:v)
  const g=solidCylinder({...part,positions})
  if(!g)return null
  for(let i=0;i<g.positions.length;i+=3) {
    g.positions[i]=cx+(g.positions[i]-cx)*ratio
    const [a,b,c]=point(g.normals,i/3)
    const n=unit([a/ratio,b,c])
    for(let k=0;k<3;k++)g.normals[i+k]=n[k]
  }
  g.features={ellipticProfiles:1}
  return g
}

export function edgeProfile(part) {
  return box(part) ?? solidCylinder(part) ?? sleeve(part) ?? elliptic(part)
}
