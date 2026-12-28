import test from 'node:test'
import assert from 'node:assert/strict'
import {edgeProfile} from './EdgeProfiles.mjs'

function prism(name, width=16, height=16) {
  const positions=[],indices=[]
  for(let end=0;end<2;end++) {
    const c=positions.length/3
    positions.push(0,0,end*12)
    for(let i=0;i<16;i++) {
      const theta=i*Math.PI/8
      positions.push(width*Math.sin(theta),height*Math.cos(theta),12*end)
      const a=c+i+1,b=c+(i+1)%16+1
      indices.push(c,a,b)
      if(!end)indices.push(a,a+17,b,b,b+17,a+17)
    }
  }
  return {name,positions,indices,metal:.5}
}

function block(name) {
  const positions=[],normals=[],indices=[]
  for(let i=0;i<3;i++)for(const sign of [-1,1]){
    const a=positions.length/3
    for(const [s,t] of [[1,1],[-1,1],[-1,-1],[1,-1]]){
      const dir=[]
      dir[i]=sign
      dir[(i+1)%3]=s
      dir[(i+2)%3]=t
      positions.push(...dir.map((x,j)=>x*[30,24,2][j]))
      normals.push(...dir.map((x,j)=>i===j?x:0))
    }
    indices.push(a,a+1,a+2,a+2,a+3,a)
  }
  return {name,positions,normals,indices,metal:.8}
}

function validate({positions:p,normals:n,indices:f},half) {
  const keys=[],edges=new Map()
  assert.equal(p.length,n.length)
  for(let i=0;i<p.length;i+=3) {
    assert(Math.abs(Math.hypot(...n.slice(i,i+3))-1)<1e-7)
    keys.push(p.slice(i,i+3).map(x=>Math.round(x*1e5)).join(','))
  }
  for(let i=0;i<f.length;i+=3){
    for(let j=0;j<3;j++){
      const a=keys[f[i+j]],b=keys[f[i+(j+1)%3]]
      assert(a && b && a!==b)
      const ab=a+'/'+b
      assert(!edges.has(ab),'duplicated oriented edge')
      edges.set(ab,b+'/'+a)
    }
  }
  for(const reverse of edges.values())assert(edges.has(reverse),'open boundary')
  for(let j=0;j<3;j++) {
    const coords=p.filter((_,i)=>i%3===j)
    assert(Math.abs(Math.max(...coords)-Math.min(...coords)-2*half[j])<1e-6)
  }
}

test('Box fillets share the corners and leave the mating surface flat',()=>{
  validate(edgeProfile(block('Bearing cap')),[30,24,2])
  validate(edgeProfile(block('Power control unit cover')),[29.84,23.84,2])
  const damaged=block('Housing')
  damaged.positions[0]+=.05
  assert.equal(edgeProfile(damaged),null)
})

test('Turned rings retain the shoulder and elliptical profiles retain the lobe extent',()=>{
  const pin=edgeProfile(prism('Carrier pin'))
  assert.equal(pin.features.toolRings,2)
  validate(pin,[16,16,6])
  validate(edgeProfile(prism('Cam lobe',16,21.8)),[16,21.8,6])
  const end=prism('Main journal')
  end.positions[3]+=.15
  assert.equal(edgeProfile(end),null)
})
