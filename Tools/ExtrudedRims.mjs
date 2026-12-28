import {builder} from './EdgeProfiles.mjs'

// Units are mm. Preserve each cap's original triangulation (including
// interior points and holes). Only replace walls proven to be complete.
const sub=([x,y],[u,v])=>[x-u,y-v]
const dot=([x,y],[u,v])=>x*u+y*v
const cross=([x,y],[u,v])=>x*v-y*u
const area=(a,b,c)=>cross(sub(b,a),sub(c,a))
const edge=(i,j)=>i<j ? i+':'+j : j+':'+i

function contour(faces) {
  const seen=new Set(), edges=new Map()
  for(const tri of faces) for(let k=0;k<3;k++) {
    const i=tri[k],j=tri[(k+1)%3], key=edge(i,j)
    const other=edges.get(key)
    if(other) {
      if(other[0]!==j) return null
      edges.delete(key)
    } else {
      if(seen.has(key)) return null
      edges.set(key,[i,j])
      seen.add(key)
    }
  }
  return edges
}

function extrude(part,z,lo,hi) {
  const x=(z+1)%3,y=(z+2)%3, length=hi-lo
  const xyz=(p,h)=>{const q=[]; q[x]=p[0];q[y]=p[1];q[z]=h;return q}
  const xy=[], byPoint=new Map(), levels=[], lookup=[], caps=[[],[]], walls=new Map()
  const {positions,indices}=part
  for(let i=0;i<positions.length;i+=3) {
    const p=[positions[i+x],positions[i+y]], key=p.join(',')
    if(!byPoint.has(key)) {
      byPoint.set(key,xy.length)
      xy.push(p)
    }
    lookup.push(byPoint.get(key))
    levels.push(+(positions[i+z]===hi))
  }
  for(let i=0;i<indices.length;i+=3) {
    const ids=[indices[i],indices[i+1],indices[i+2]]
    const [a,b,c]=ids.map(id=>lookup[id]), side=levels[ids[0]]
    if(ids.every(id=>levels[id]===side)) {
      const d=area(xy[a],xy[b],xy[c])
      if(Math.abs(d)<1e-5) return null
      caps[side].push(d>0?[a,b,c]:[a,c,b])
    } else {
      // Every wall must consist of exactly two triangles sharing a
      // diagonal across the same pair of corresponding cap edges.
      const p=Math.min(a,b,c), q=Math.max(a,b,c)
      if(p===q || [a,b,c].some(v=>v!==p && v!==q)) return null
      let mask=0
      for(const id of ids) mask|=1<<(levels[id]+(lookup[id]===q?2:0))
      if(![7,11,13,14].includes(mask)) return null
      const key=edge(p,q), w=walls.get(key)||[]
      w.push(mask)
      walls.set(key,w)
    }
  }
  const edges=contour(caps[0]), upper=contour(caps[1])
  if(!edges || !upper || edges.size<3 || edges.size>768 ||
     edges.size!==upper.size || edges.size!==walls.size) return null
  const incoming=[],outgoing=[]
  for(const [key,[a,b]] of edges) {
    const wall=walls.get(key)
    if(upper.get(key)?.[0]!==a || wall?.length!==2 ||
       ![6,9].includes(wall[0]&wall[1]) || outgoing[a] || incoming[b]) return null
    const [u,v]=sub(xy[b],xy[a]), len=Math.hypot(u,v)
    if(len<.075) return null
    outgoing[a]=incoming[b]={len,n:[-v/len,u/len]}
  }
  const shifts=[],blends=[]
  let width=Math.min(length*.19,/casting|case|block|housing|cover|caliper/i.test(part.name)?.75:.36)
  for(const [i] of edges.values()) {
    const prev=incoming[i], next=outgoing[i]
    if(!prev) return null
    const d=dot(prev.n,next.n)
    if(d<-.84) return null
    const m=prev.n.map((x,j)=>(x+next.n[j])/(1+d))
    width=Math.min(width,.22*Math.min(prev.len,next.len)/Math.hypot(...m))
    shifts[i]=m
    // Blend normals along sampled curves, retain distinct lands at corners.
    if(d>.955) blends[i]=m.map(x=>x/Math.hypot(...m))
  }
  const offset=(i,w)=>shifts[i]?xy[i].map((x,j)=>x+w*shifts[i][j]):xy[i]
  const tris=caps.flat()
  // Every signed triangle area follows a quadratic over the entire inset.
  // Limit the width if even an intermediate configuration folds or pinches.
  function stable(w) {
    const inner=xy.map((_,i)=>offset(i,w))
    for(const [a,b,c] of tris) {
      const start=area(xy[a],xy[b],xy[c]), end=area(inner[a],inner[b],inner[c])
      if(end<.2*start) return false
      const mid=area(offset(a,w*.5),offset(b,w*.5),offset(c,w*.5))
      // Middle Bernstein coefficient bounds the quadratic by convexity.
      if(2*mid-.5*(start+end)<.2*start) return false
    }
    return true
  }
  while(width>=.026 && !stable(width)) width*=.5
  if(width<.026) return null

  const g=builder({insetRims:1})
  const ends=caps.map((cap,k)=>{
    const h=k?hi:lo, sign=k?1:-1, vertices=new Map()
    function vertex(i) {
      if(!vertices.has(i)) vertices.set(i,g.vertex(xyz(offset(i,width),h),xyz([0,0],sign)))
      return vertices.get(i)
    }
    for(const face of cap) g.triangle(...face.map(vertex))
    return {h,sign,vertex}
  })
  const steps=width>.17?2:1
  for(const [i,j] of edges.values()) {
    const endsOfWall=ends.map(({h,sign,vertex})=>{
      let prev=[vertex(i),vertex(j)]
      for(let s=1;s<=steps;s++) {
        const a=s*Math.PI/(steps*2), sin=Math.sin(a), cos=Math.cos(a)
        const row=[i,j].map(id=>{
          const n=blends[id]||outgoing[i].n
          return g.vertex(xyz(offset(id,width*(1-sin)),h-sign*width*(1-cos)),
            xyz(n.map(x=>-x*sin),sign*cos))
        })
        g.quad(prev[0],prev[1],row[1],row[0])
        prev=row
      }
      return prev
    })
    const [[a,b],[c,d]]=endsOfWall
    g.quad(a,b,d,c)
  }
  return g
}

export function extrudedRim(part) {
  const {positions,indices}=part
  if(indices.length<24 || indices.length%3 || indices.length>10000) return null
  for(let z=0;z<3;z++) {
    let a=positions[z],b,ok=true
    for(let i=z+3;i<positions.length;i+=3) {
      const h=positions[i]
      if(h===a) continue
      if(b===undefined) b=h
      else if(b!==h) {ok=false;break}
    }
    if(!ok || b===undefined || Math.abs(a-b)<.2) continue
    const result=extrude(part,z,Math.min(a,b),Math.max(a,b))
    if(result) return result
  }
  return null
}
