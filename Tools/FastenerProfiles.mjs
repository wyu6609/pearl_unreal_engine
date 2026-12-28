// Millimetres in the original Three bind pose. Pattern choices, pitches and
// visual clearances below are drafting estimates, not service specifications.
const tau = 2 * Math.PI
const dot = (a,b) => a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
const sub = (a,b) => a.map((x,i)=>x-b[i])
const add = (a,b,s=1) => a.map((x,i)=>x+b[i]*s)
const unit = a => { const d=Math.hypot(...a); return a.map(x=>x/d) }
const cross = ([x,y,z],[i,j,k]) => [y*k-z*j,z*i-x*k,x*j-y*i]
const point = (array,i) => [array[i],array[i+1],array[i+2]]

// Only replace a pair of identical circular caps and a straight lateral
// surface. Decline stepped, tapered, bored, grouped or pre-threaded pieces.
function prism(part, sides) {
  const counts = new Map()
  for (const index of part.indices) {
    const p=point(part.positions,index*3)
    const key=p.map(x=>x.toFixed(3)).join()
    const found=counts.get(key)
    if(found) ++found.n
    else counts.set(key,{p,n:1})
  }
  const all=[...counts.values()]
  const ends=all.filter(x=>x.n===sides)
  if(ends.length!==2 || all.length!==2*sides+2) return null
  const [a,b]=ends.map(e=>e.p)
  const axis=unit(sub(b,a))
  const length=Math.hypot(...sub(b,a))
  if(length<1) return null
  let edge
  for(const {p} of all) {
    if(p===a || p===b) continue
    const d=dot(axis,sub(p,a))
    if(Math.min(Math.abs(d),Math.abs(d-length))>.001) return null
    const r=sub(p,d<length/2?a:b)
    if(!edge) edge=r
    if(Math.abs(Math.hypot(...r)-Math.hypot(...edge))>.001) return null
  }
  const radius=Math.hypot(...edge)
  if(!(radius>1.5)) return null
  return {a,b,axis,length,radius,u:unit(edge)}
}

function mesh() {
  const positions=[],normals=[],indices=[],features={}
  function vertex(p,n) {
    positions.push(...p)
    normals.push(...unit(n))
    return positions.length/3-1
  }
  // Rings run anticlockwise looking down the positive local axis.
  function bridge(a,b) {
    for(let i=0;i<a.length;++i) {
      const j=(i+1)%a.length
      indices.push(a[i],a[j],b[j],a[i],b[j],b[i])
    }
  }
  return {positions,normals,indices,features,vertex,bridge}
}

const bores = new Map([
  ['Strut tower nut',5],['Column mounting nut',5],['Sensor nut',3],
  ['Knuckle bolt fastener',7],['Booster flange nut',4],['Roof cap flange nut',4]
])

function hexHead(g,{a,b,axis,length,radius,u},name) {
  const v=cross(axis,u)
  const radiusCut=Math.min(.60,radius*.066,length*.135)
  const bore=bores.get(name)
  const shape=[]
  // Keep wrench flats parallel. Clip each of the six longitudinal corners
  // and turn a narrow counterslope into both bearing faces.
  for(let i=0;i<6;++i) {
    const t=tau*i/6
    const ray=angle=>add(u.map(x=>x*Math.cos(angle)),v,Math.sin(angle))
    const corner=ray(t)
    for(const sign of [-1,1]) {
      const next=ray(t+sign*tau/6)
      shape.push(add(corner,sub(next,corner),.032))
    }
  }
  const edge=(p,i,r)=>add(p,shape[i%12],r)
  function band(p,q,r,s) {
    for(let i=0;i<12;++i) {
      const start=edge(p,i,r), end=edge(p,i+1,r), top=edge(q,i,s)
      const n=cross(sub(end,start),sub(top,start))
      const va=g.vertex(start,n), vb=g.vertex(end,n)
      const vc=g.vertex(edge(q,i+1,s),n), vd=g.vertex(top,n)
      g.indices.push(va,vb,vc,va,vc,vd)
    }
  }
  const x=add(a,axis,radiusCut),y=add(b,axis,-radiusCut)
  band(a,x,radius-radiusCut,radius)
  band(x,y,radius,radius)
  band(y,b,radius,radius-radiusCut)
  g.features.hexChamfers=1
  // Make the nut's hole a real through-bore. Match the stud diameter and
  // account for the bore's chord error so flats never bite into the crest.
  const ring=Array.from({length:24},(_,i)=>add(u.map(x=>x*Math.cos(i*tau/24)),v,Math.sin(i*tau/24)))
  const hole=(bore+.08)/Math.cos(Math.PI/24)
  if(bore) {
    const inner=p=>ring.map(d=>g.vertex(add(p,d,hole),d.map(x=>-x)))
    g.bridge(inner(b),inner(a))
    g.features.nutBores=1
  }
  for(const [p,sign] of [[a,-1],[b,1]]) {
    const normal=axis.map(x=>x*sign)
    const rim=shape.map((_,i)=>g.vertex(edge(p,i,radius-radiusCut),normal))
    const centre=bore?null:g.vertex(p,normal)
    const inner=bore?ring.map(d=>g.vertex(add(p,d,hole),normal)):null
    function face(i,j,k){ if(sign===1) g.indices.push(i,j,k);else g.indices.push(i,k,j) }
    for(let i=0;i<12;++i) {
      const j=(i+1)%12
      if(!bore) { face(centre,rim[i],rim[j]); continue }
      const k=(2*i+23)%24
      face(inner[k],rim[i],inner[(k+1)%24])
      face(inner[(k+1)%24],rim[i],rim[j])
      face(inner[(k+1)%24],rim[j],inner[(k+2)%24])
    }
  }
}

// Threaded end selector, pitch and length. Each profile is limited to the
// part of the shaft visible at the interface or after separation.
const shanks=new Map([
  ['Wheel stud',[2,0,1.5,24]], ['Strut tower stud',[1,1,1.25,19]],
  ['Strut to knuckle bolt',[0,1,1.5,18]], ['Column mounting stud',[1,-1,1.25,14]],
  ['Rack lower mounting bolt',[1,1,1.5,14]], ['Tie joint stud thread',[1,1,1.5,22]],
  ['Sensor stud',[0,1,1,13]], ['Booster stud',[0,1,1.25,14]],
  ['Upper shock mount bolt',[1,1,1.5,16]], ['Roof cap retaining stud',[1,-1,1.25,10]]
])

function threaded(g,frame,name) {
  const [component,side,pitch,reach]=shanks.get(name)
  const {a,b,length,radius,u}=frame
  const direction=side||Math.sign(a[component])
  if(Math.abs(frame.axis[component])<.9999 || reach>length || radius<2*pitch) return false
  const base=frame.axis[component]*direction>0?a:b
  const axis=frame.axis.map(x=>base===a?x:-x)
  const v=cross(axis,u)
  const wheel=name==='Wheel stud'
  const count=wheel?28:48
  const cut=Math.min(.5,.35*pitch)
  const start=length-reach
  const runout=length-cut
  const ray=t=>add(u.map(x=>x*Math.cos(t)),v,Math.sin(t))
  const at=(d,h,r)=>add(add(base,axis,h),d,r)
  const ring=(h,r,n=0,size=count)=>Array.from({length:size},(_,i)=>{
    const d=ray(tau*i/size)
    return g.vertex(at(d,h,r),add(d,axis,n))
  })
  function cap(h,r,sign,size) {
    const n=axis.map(x=>sign*x)
    const c=g.vertex(add(base,axis,h),n)
    const ids=Array.from({length:size},(_,i)=>g.vertex(at(ray(tau*i/size),h,r),n))
    for(let i=0;i<size;++i) {
      const j=(i+1)%size
      if(sign===1) g.indices.push(c,ids[i],ids[j])
      else g.indices.push(c,ids[j],ids[i])
    }
  }
  // Press-fit splines lie inside the hub flange. The exposed end is threaded,
  // never knurled. Keep the teeth inside the shank's original outer radius.
  const rootCount=wheel?2*count:count
  cap(0,radius-cut,-1,rootCount)
  g.bridge(ring(0,radius-cut,-1,rootCount),ring(cut,radius,-1,rootCount))
  const entry=ring(start,radius)
  if(wheel) {
    const spline=h=>Array.from({length:rootCount},(_,i)=>{
      const d=ray(tau*i/rootCount)
      return g.vertex(at(d,h,radius-(i%2)*.28),d)
    })
    const flank=spline(1.7),end=spline(13.4),exit=ring(14,radius,0,rootCount)
    g.bridge(ring(cut,radius,0,rootCount),flank)
    g.bridge(flank,end)
    g.bridge(end,exit)
    for(let i=0;i<count;++i){
      const j=(i+1)%count
      g.indices.push(exit[2*i],exit[2*i+1],entry[i],exit[2*i+1],entry[j],entry[i],
        exit[2*i+1],exit[2*j],entry[j])
    }
    g.features.pressKnurls=1
  } else g.bridge(ring(cut,radius),entry)
  // Sample four profile corners on each continuous turn. Each column's
  // station index shifts by one after a quarter revolution. Zip adjacent
  // columns by station to close a true helix without a discontinuous seam.
  const rows=Math.floor((runout-start)*4/pitch)-1
  const columns=[]
  for(let i=0;i<=count;++i) {
    const d=ray(tau*i/count)
    const tangent=cross(axis,d)
    const offset=Math.floor(4*i/count)
    const ids=[]
    for(let j=0;j<rows;++j) {
      if(i===count){ids.push(columns[0].ids[j]);continue}
      const h=start+(j+1+4*i/count-offset)*pitch/4
      const phase=(j+4-offset)%4
      const fade=Math.min(1,(h-start)/pitch,(runout-h)/pitch)
      const slope=(phase===0||phase===1?-1:1)*fade
      const r=radius-((phase===1 || phase===2) ? .47*pitch*fade : 0)
      ids.push(g.vertex(at(d,h,r),add(add(d,axis,-slope),tangent,slope*pitch/(tau*r))))
    }
    columns.push({ids,offset})
  }
  const exit=ring(runout,radius)
  for(let i=0;i<count;++i) {
    const j=(i+1)%count
    const f=columns[i],t=columns[i+1],step=t.offset-f.offset
    const l=[entry[i],...f.ids,exit[i]], r=[entry[j],...t.ids,exit[j]]
    if(step)g.indices.push(l[0],r[0],r[1])
    for(let k=0;k<=rows-step;++k) {
      const m=k+step
      g.indices.push(l[k],r[m],r[m+1],l[k],r[m+1],l[k+1])
    }
    if(step)g.indices.push(l[rows],r[rows+1],l[rows+1])
  }
  g.bridge(ring(runout,radius,1),ring(length,radius-cut,1))
  cap(length,radius-cut,1,count)
  g.features.threadedShanks=1
  return true
}

export function fastenerProfile(part) {
  const {id,name,indices}=part
  if(/^(shell|cabin|spareBag|lamp.*|leftTrim|rightTrim)$/.test(id)) return null
  const thread=shanks.has(name)
  if(!thread && (indices.length!==72 || !/\b(bolts?|nuts?|screws?|fasteners?|flange head)\b/i.test(name))) return null
  const sides=indices.length/12
  if(!Number.isInteger(sides) || sides<6 || sides>32) return null
  const frame=prism(part,sides)
  if(!frame)return null
  const g=mesh()
  if(thread) {
    if(!threaded(g,frame,name))return null
    // A ten-sided donor has slightly smaller across-flat bounds than a
    // circular shank. Keep the same centre and per-axis extents, including
    // in the rotated wheel batches. Transform normals by inverse transpose.
    const span=(array,k)=>{
      let lo=Infinity, hi=-Infinity
      for(let j=k;j<array.length;j+=3) {
        lo=Math.min(lo,array[j])
        hi=Math.max(hi,array[j])
      }
      return [lo,hi]
    }
    for(let k=0;k<3;++k) {
      const [a,b]=span(part.positions,k),[x,y]=span(g.positions,k)
      const ratio=(b-a)/(y-x)
      for(let j=k;j<g.positions.length;j+=3) {
        g.positions[j]=a+(g.positions[j]-x)*ratio
        g.normals[j]/=ratio
      }
    }
    for(let i=0;i<g.normals.length;i+=3) {
      const n=unit(point(g.normals,i))
      for(let k=0;k<3;++k)g.normals[i+k]=n[k]
    }
  } else hexHead(g,frame,name)
  const {positions,normals,features}=g
  return {positions,normals,indices:g.indices,features}
}
