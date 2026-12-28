import test from 'node:test'
import assert from 'node:assert/strict'
import {extrudedRim} from './ExtrudedRims.mjs'

function prism(points,faces,loops) {
  const n=points.length,positions=[],indices=[]
  for(const z of [-2,2]) for(const p of points) positions.push(...p,z)
  for(const [i,j,k] of faces) indices.push(k,j,i,i+n,j+n,k+n)
  for(const loop of loops) for(let k=0;k<loop.length;k++) {
    const i=loop[k],j=loop[(k+1)%loop.length]
    indices.push(i,j,i+n,j,j+n,i+n)
  }
  return {name:'Test casting',positions,indices}
}
function bracket() {
  return prism([[0,0],[16,0],[16,4],[4,4],[4,12],[0,12]],
    [[0,1,3],[1,2,3],[0,3,5],[3,4,5]],[[0,1,2,3,4,5]])
}
function ring(w) {
  const points=[],faces=[]
  for(const r of [12,12-w]) points.push([-r,-r],[r,-r],[r,r],[-r,r])
  for(let i=0;i<4;i++) {
    const j=(i+1)%4
    faces.push([i,j,i+4],[j,j+4,i+4])
  }
  return prism(points,faces,[[0,1,2,3],[4,7,6,5]])
}
const sub=(p,q)=>p.map((v,i)=>v-q[i])
const dot=(p,q)=>p.reduce((s,v,i)=>s+v*q[i],0)
const cross=([x,y,z],[a,b,c])=>[y*c-z*b,z*a-x*c,x*b-y*a]
const point=(p,i)=>p.slice(i*3,i*3+3)
const bounds=p=>[0,1,2].flatMap(i=>{
  const a=p.filter((_,j)=>j%3===i)
  return [Math.min(...a),Math.max(...a)]
})

function check(part) {
  const g=extrudedRim(part)
  const {positions,normals,indices}=g
  assert.deepEqual(g.features,{insetRims:1})
  assert.deepEqual(bounds(positions),bounds(part.positions))
  assert(positions.length===normals.length && indices.length>part.indices.length)
  const edges=new Map()
  let volume=0
  for(let i=0;i<indices.length;i+=3) {
    const ids=indices.slice(i,i+3)
    const pts=ids.map(j=>point(positions,j))
    const [a,b,c]=pts
    const n=cross(sub(b,a),sub(c,a))
    assert(Math.hypot(...n)>1e-8)
    volume+=dot(n,a)/6
    for(let k=0;k<3;k++) {
      const normal=point(normals,ids[k])
      assert(dot(n,normal)>0 && Math.abs(Math.hypot(...normal)-1)<1e-8)
      const x=pts[k].join(),y=pts[(k+1)%3].join()
      const key=x<y?x+'/'+y:y+'/'+x
      const [hits,balance]=edges.get(key)??[0,0]
      edges.set(key,[hits+1,balance+(x<y?1:-1)])
    }
  }
  for(const [hits,balance] of edges.values()) assert(hits===2 && balance===0)
  assert(volume>0)
  return g
}

test('concave outline remains closed on all three axes with a split-index donor',()=>{
  const part=bracket()
  for(let axis=0;axis<3;axis++) {
    const positions=part.indices.flatMap(i=>{
      const p=point(part.positions,i)
      return p.slice(axis).concat(p.slice(0,axis))
    })
    check({...part,positions,indices:part.indices.map((_,i)=>i)})
  }
})

test('inner and outer rim shrink the metal land without closing thin bores',()=>{
  for(const width of [.21,4]) {
    const {positions}=check(ring(width))
    for(let i=0;i<positions.length;i+=3) {
      const [x,y,z]=positions.slice(i,i+3)
      const r=Math.max(Math.abs(x),Math.abs(y))
      assert(r>=12-width && r<=12)
      if(Math.abs(z)===2) assert(r>12-width && r<12)
    }
  }
})

test('open, nonmatching, doubly covered and dangerously thin extrusions stay untouched',()=>{
  const part=bracket()
  const open=part.indices.slice(0,-3)
  assert.equal(extrudedRim({...part,indices:open}),null)
  assert.equal(extrudedRim({...part,indices:open.concat(open.slice(-3))}),null)
  assert.equal(extrudedRim({...part,indices:part.indices.slice(3)}),null)
  assert.equal(extrudedRim(ring(.01)),null)
  part.positions[0]+=.1
  assert.equal(extrudedRim(part),null)
})
