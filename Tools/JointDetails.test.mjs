import test from 'node:test'
import assert from 'node:assert/strict'
import {jointDetails} from './JointDetails.mjs'

const sub=(a,b)=>a.map((x,i)=>x-b[i])
const dot=(a,b)=>a.reduce((s,x,i)=>s+x*b[i],0)
const cross=([a,b,c],[x,y,z])=>[b*z-c*y,c*x-a*z,a*y-b*x]
const point=(p,i)=>p.slice(3*i,3*i+3)
const extent=(p,i)=>{
  const xs=p.filter((_,j)=>j%3===i)
  return [Math.min(...xs),Math.max(...xs)]
}

// Check the added geometry independently since its roots intersect the host.
function check(part,{indices,positions,normals,replace}) {
  assert.equal(positions.length,normals.length)
  assert.equal(indices.length%3,0)
  for(let i=0;i<3;i++) {
    const [lo,hi]=extent(part.positions,i), [x,y]=extent(positions,i)
    assert(x>=lo-.001 && y<=hi+.001)
    if(replace) assert(Math.abs(x-lo)<.001 && Math.abs(y-hi)<.001)
  }
  const edges=new Map()
  let volume=0
  for(let i=0;i<indices.length;i+=3) {
    const ids=indices.slice(i,i+3)
    const [a,b,c]=ids.map(j=>point(positions,j))
    const n=cross(sub(b,a),sub(c,a))
    assert(Math.hypot(...n)>.001)
    volume+=dot(n,a)/6
    for(let k=0;k<3;k++) {
      const x=ids[k],y=ids[(k+1)%3]
      assert(Number.isInteger(x) && x>=0 && 3*x<positions.length)
      const normal=point(normals,x)
      assert(Math.abs(Math.hypot(...normal)-1)<1e-6)
      assert(dot(n,normal)>0)
      const edge=x<y?x+'/'+y:y+'/'+x
      const [count,direction]=edges.get(edge)??[0,0]
      edges.set(edge,[count+1,direction+Math.sign(x-y)])
    }
  }
  assert(volume>0)
  for(const [count,direction] of edges.values()) assert(count===2 && direction===0)
}

test('manifold weld adds a bore and rippled crown inside the original sleeve envelope',()=>{
  const part={id:'manifold',name:'Runner weld',positions:[-1446,778,-17,-1441,822,27]}
  const mesh=jointDetails(part)
  assert.equal(mesh.replace,true)
  assert.deepEqual(mesh.features,{weldBeads:1})
  check(part,mesh)
  const crown=[]
  for(let i=0;i<mesh.positions.length;i+=3) {
    const [x,y,z]=mesh.positions.slice(i,i+3)
    const r=Math.hypot(y-800,z-5)
    assert(r>=19-.0001 && r<=22.0001)
    if(Math.abs(x+1443.2)<.001) crown.push(r)
  }
  assert(Math.max(...crown)-Math.min(...crown)>.15)
  assert.equal(jointDetails({...part,positions:part.positions.map(x=>x/1000)}),null)
})

test('both front spring seats have closed fillet welds at their strut junctions',()=>{
  for(const side of [-1,1]) {
    const part={id:'strut',name:'Front spring perch',
      positions:[-1405.54,598.1,side*514.22,-1240.44,651.38,side*677.61]}
    const mesh=jointDetails(part)
    assert(!mesh.replace)
    check(part,mesh)
    const a=[47,420,-91*side]
    for(let i=0;i<mesh.positions.length;i+=3) {
      const q=sub(mesh.positions.slice(i,i+3),[-1345,424,639*side])
      const h=dot(a,q)/Math.hypot(...a)
      const r=Math.hypot(...cross(a,q))/Math.hypot(...a)
      assert(h>201 && h<207.1 && r>27.5 && r<33)
    }
  }
})

test('Pearl ID strokes follow the actual rear motor surface at two donor resolutions',()=>{
  // A synthetic shell avoids feeding the generated export back into the pass.
  for(const sides of [24,144]) {
    const part={id:'rear',name:'Motor barrel',catalogId:1150,positions:[],indices:[]}
    for(let i=0;i<sides;i++) {
      const a=i*Math.PI*2/sides,j=2*i,k=2*((i+1)%sides)
      for(const z of [-173,-7]) part.positions.push(1526.245+122*Math.cos(a),364+122*Math.sin(a),z)
      part.indices.push(j,k,k+1,j,k+1,j+1)
    }
    const original=structuredClone(part)
    const mesh=jointDetails(part)
    assert.deepEqual(part,original)
    assert.deepEqual(mesh.features,{catalogMarks:1})
    assert(!mesh.replace)
    check(part,mesh)
    assert.deepEqual(jointDetails(part),mesh)
    assert.notDeepEqual(jointDetails({...part,catalogId:1151}).positions,mesh.positions)
    for(let i=0;i<mesh.positions.length;i+=3) {
      const [x,y,z]=mesh.positions.slice(i,i+3)
      // The point on the actual polygon lies on one of its tangent planes.
      const d=Math.max(...Array.from({length:sides},(_,j)=>{
        const a=(2*j+1)*Math.PI/sides
        return (x-1526.245)*Math.cos(a)+(y-364)*Math.sin(a)
      }))-122*Math.cos(Math.PI/sides)
      assert(z>-94 && z< -86 && d>-.161 && d<.321 && Math.abs(d)>.1)
    }
    for(const catalogId of [0,10000,undefined]) assert.equal(jointDetails({...part,catalogId}),null)
    assert.equal(jointDetails({...part,indices:[]}),null)
    assert.equal(jointDetails({...part,name:'Wheel'}),null)
  }
})
