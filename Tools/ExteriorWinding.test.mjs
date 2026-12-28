// Offline geometry audit for the imported Original Pearl exterior.
// Evaluate face areas in UE cm with its clockwise triangle convention.
import { test } from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
const car = ext => readFileSync(new URL('../Content/Pearl/Data/Car.'+ext, import.meta.url))
const { vertices, indices, sections } = JSON.parse(car('json'))
const data = car('bin')
const coords = new Float32Array(data.buffer, data.byteOffset, vertices*6)
const ids = new Uint32Array(data.buffer, data.byteOffset+vertices*24, indices)
function point(i) {
  const n = ids[i]*6
  return [-coords[n]*100,-coords[n+2]*100,coords[n+1]*100-80]
}
function winding({start,count}) {
  let total=0, inside=0
  for(let j=start;j<start+count;j+=3) {
    const a=point(j), u=point(j+2).map((x,k)=>x-a[k]), v=point(j+1).map((x,k)=>x-a[k])
    const area=[u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0]]
    const w=Math.hypot(...area)
    if(area.reduce((n,x,k)=>n+x*a[k],0)<0) inside+=w
    total+=w
  }
  return { total, inside }
}
test('Pearl roof and upper pillars retain paint separately from glazing and roof rails', () => {
  for (const id of ['roofSkin','shell','frontLeft','rearLeft','frontRight','rearRight']) {
    assert(sections.some(s=>s.id===id && s.finish==='pearl-paint'),id)
  }
  assert(sections.some(s=>s.finish==='smoked-moonroof'))
  assert(!sections.some(s=>s.id.startsWith('roofRail') && s.finish==='pearl-paint'))
  const eligible = sections.filter(s=>s.finish==='pearl-paint'||s.finish==='windshield'||
    s.finish==='smoked-moonroof'||s.finish?.includes('glass'))
  const inverted = eligible.filter(s=>{
    const {total,inside}=winding(s)
    return total>12 && inside>.97*total
  })
  // Regression fingerprint of the source, to compare against the UE log.
  // If future source geometry has outward winding this count must change.
  assert.equal(inverted.length,136)
  assert.equal(inverted.reduce((n,s)=>n+s.count/3,0),40352)
  assert(inverted.some(s=>s.id==='roofSkin' && s.finish==='pearl-paint'))
})

function part(id, name, expected=2) {
  const matches = sections.filter(s=>s.id===id && s.name===name)
  assert.equal(matches.length,expected,name)
  return matches
}
function span(s,axis=2) {
  const samples = Array.from(ids.subarray(s.start,s.start+s.count),i=>coords[6*i+axis]*1000)
  return [Math.min(...samples),Math.max(...samples)]
}
test('SE blue is limited to the two front strut housings and their welded hardware',()=>{
  const painted = new Map([['Front strut body',2],['Front spring perch',2],
    ['Front knuckle clevis',4],['Stabilizer link tab',2]])
  const blue = ([r,g,b]) => b>.32 && b>2.6*g && g>4*r
  for (const [name,count] of painted) for (const s of part('strut',name,count)) {
    assert(blue(s.color),name)
    assert.equal(s.rough,.34)
    assert(s.metal<.1)
  }
  for (const s of sections.filter(s=>['strut','rearShock','rearSpring'].includes(s.id))) {
    assert.equal(blue(s.color),s.id==='strut' && painted.has(s.name),s.name)
  }
  for (const [id,name,rough] of [
    ['strut','Upper spring seat',.34],['strut','Front strut top plate',.34],
    ['strut','SE front coil',.28],['rearSpring','Rear SE coil spring',.28],
    ['rearShock','Gas damper',.34],['rearShock','Lower shock mount',.34],
  ]) {
    for (const s of part(id,name)) {
      const hi=Math.max(...s.color), lo=Math.min(...s.color)
      assert(hi<.04 && lo>.005 && hi-lo<.01, name)
      assert.equal(s.rough,rough)
      assert(s.metal<.1)
    }
  }
  for(const [id,rod,boot] of [['strut','Front strut piston rod','Front strut bellows'],
    ['rearShock','Damper piston rod','Dust cover']]) {
    for(const s of part(id,rod)) assert(s.metal>.9 && s.rough<.2)
    for(const s of part(id,boot)) assert(s.metal<.1 && s.rough>.6)
  }
  for(const bolt of part('strut','Strut to knuckle bolt',4)) {
    assert(span(bolt,1)[0]>427, 'bolt must clear the front carrier bearing ring')
  }
})
test('The assembled crank meets the input and all four pins meet the carrier',()=>{
  const close=(a,b)=>assert(Math.abs(a-b)<.01, a+' vs '+b+' mm')
  const end=Math.max(...part('engine','Main journal',5).map(s=>span(s)[1]))
  const hub=span(part('powerSplit','Input hub',1)[0])
  const carrier=span(part('powerSplit','Planet carrier',1)[0])
  close(end,hub[0])
  close(end,span(part('powerSplit','Damper hub',1)[0])[0])
  assert(hub[0]<carrier[0] && hub[1]>carrier[1])
  for(const pin of part('powerSplit','Carrier pin',4)) close(carrier[1],span(pin)[0])
})
