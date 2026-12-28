import test from 'node:test'
import assert from 'node:assert/strict'
import {fastenerProfile} from './FastenerProfiles.mjs'

// Closed donor prism in Three coordinates with one centre per cap. Use
// synthetic inputs since Car.bin already contains the profiled output.
function donor(name,sides,radius,length,axis=1) {
  const positions=[],indices=[]
  const p=(x,y,z)=>{
    const xyz=axis===1?[x,y,z]:[z,x,y]
    positions.push(...xyz)
  }
  for(const y of [0,length]) {
    p(0,y,0)
    for(let i=0;i<sides;++i) {
      const t=2*Math.PI*i/sides
      p(radius*Math.sin(t),y,radius*Math.cos(t))
    }
  }
  const top=sides+1
  for(let i=1;i<=sides;++i) {
    const j=i%sides+1
    indices.push(0,j,i, top,i+top,j+top, i,j,j+top, i,j+top,i+top)
  }
  return {name,id:'strut',positions,indices}
}

const sub=(a,b)=>a.map((x,i)=>x-b[i])
const cross=([a,b,c],[x,y,z])=>[b*z-c*y,c*x-a*z,a*y-b*x]
const dot=(a,b)=>a.reduce((s,x,i)=>s+x*b[i],0)
const triples=(xs,i)=>xs.slice(3*i,3*i+3)

function checkMesh(original,mesh) {
  const {positions,normals,indices}=mesh
  assert.equal(positions.length,normals.length)
  assert.ok(indices.every(i=>Number.isInteger(i)&&i>=0&&3*i<positions.length))
  for(let i=0;i<3;++i) {
    const start=original.positions.filter((_,j)=>j%3===i)
    const end=positions.filter((_,j)=>j%3===i)
    assert(Math.max(...end)<=Math.max(...start)+.001)
    assert(Math.min(...end)>=Math.min(...start)-.001)
    assert(Math.abs(Math.min(...start)+Math.max(...start)-Math.min(...end)-Math.max(...end))<.001)
  }
  const edges=new Map()
  for(let i=0;i<indices.length;i+=3) {
    const face=indices.slice(i,i+3)
    const [a,b,c]=face.map(j=>triples(positions,j))
    const normal=cross(sub(b,a),sub(c,a))
    assert(Math.hypot(...normal)>.00001)
    let direction=0
    const ids=face.map(j=>triples(positions,j).map(x=>Math.round(x*1e5)).join('/'))
    for(let k=0;k<3;++k) {
      const n=triples(normals,face[k])
      assert(Math.abs(Math.hypot(...n)-1)<1e-8)
      direction+=dot(normal,n)
      const x=ids[k], y=ids[(k+1)%3], key=x<y?x+','+y:y+','+x
      const edge=edges.get(key)||{uses:0,sign:0}
      edge.uses++
      edge.sign+=x<y?1:-1
      edges.set(key,edge)
    }
    assert(direction>0,'Outward normals and winding must agree')
  }
  for(const e of edges.values()) assert(e.uses===2 && e.sign===0,'Closed mesh with matched seams')
}

test('Hex flats remain crisp and the tower nut clears its threaded stud',()=>{
  const src=donor('Strut tower nut',6,10,10)
  const nut=fastenerProfile(src)
  checkMesh(src,nut)
  assert.deepEqual(nut.features,{hexChamfers:1,nutBores:1})
  for(let i=0;i<nut.positions.length;i+=3)
    assert(Math.hypot(nut.positions[i],nut.positions[i+2])>5)
  const bolt=donor('Knuckle bolt',6,14,11)
  const head=fastenerProfile(bolt)
  checkMesh(bolt,head)
  assert.equal(head.features.nutBores,undefined)
})

test('Stud crest follows the helix through the seam and has a clean lead-in',()=>{
  const src=donor('Strut tower stud',18,5,28)
  const q=fastenerProfile(src)
  checkMesh(src,q)
  assert.equal(q.features.threadedShanks,1)
  const roots=[]
  for(let i=0;i<q.positions.length;i+=3){
    const [x,y,z]=q.positions.slice(i,i+3)
    if(y>11 && y<26 && Math.hypot(x,z)<4.55){
      // Undo the inherited across-flat extent of the 18-sided donor.
      const phase=y/1.25-Math.atan2(x/Math.cos(Math.PI/18),z)/(2*Math.PI)
      roots.push(Math.round((phase-Math.floor(phase))*1000))
    }
  }
  assert(roots.length>300)
  assert.equal(new Set(roots).size,2,'Two helical root edges per turn, not stacked toruses')
})

test('Wheel knurl occupies the press-fit end and keeps mirrored wheel studs in bounds',()=>{
  for(const sign of [-1,1]){
    const src=donor('Wheel stud',10,6,66,2)
    src.id='suspension'
    src.positions=src.positions.map((x,i)=>i%3===2?sign*(x+803):x)
    const q=fastenerProfile(src)
    checkMesh(src,q)
    assert.equal(q.features.pressKnurls,1)
    let ridge=0
    for(let i=2;i<q.positions.length;i+=3)
      if(Math.abs(Math.abs(q.positions[i])-804.7)<.001)++ridge
    assert.equal(ridge,56) // 28 alternating crest / root pairs
  }
})

test('Leave nonhardware, tapered, combined and already detailed pieces alone',()=>{
  const bolt=donor('Mounting bolt',6,8,8)
  for(const id of ['cabin','shell','lampLeft']) assert.equal(fastenerProfile({...bolt,id}),null)
  assert.equal(fastenerProfile({...bolt,name:'Wrench'}),null)
  assert.equal(fastenerProfile({...bolt,indices:[...bolt.indices,...bolt.indices]}),null)
  const head=fastenerProfile(bolt)
  assert.equal(fastenerProfile({...bolt,...head}),null)
  bolt.positions[5]*=.75
  assert.equal(fastenerProfile(bolt),null)
})
