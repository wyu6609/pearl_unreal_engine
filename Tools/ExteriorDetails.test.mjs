// Run after ExportPearl.mjs with node --test Tools/ExteriorDetails.test.mjs.
// Read the shipped triangles directly, independent of Three.js and the generator.
import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'

const asset = ext => readFileSync(new URL('../Content/Pearl/Data/Car.'+ext,import.meta.url))
const { sections, vertices, indices } = JSON.parse(asset('json'))
const bytes = asset('bin')
const xyz = new Float32Array(bytes.buffer,bytes.byteOffset,vertices*6)
const faces = new Uint32Array(bytes.buffer,bytes.byteOffset+vertices*24,indices)
const point = i => [0,1,2].map(axis => 1000*xyz[6*i+axis])
const points = s => Array.from(new Set(faces.subarray(s.start,s.start+s.count)),point)
function parts(name,count=1,id='washers') {
  const group = sections.filter(s => s.id===id && s.name===name)
  assert.equal(group.length,count,id+' / '+name)
  return group
}

// Project along Y for the windshield and X for the rear glass. The rubber
// lip should follow the actual pane triangles all the way to each tip.
function clearance(finish,axis) {
  const glass = sections.find(s => s.finish===finish)
  assert(glass,finish)
  const u = 1-axis, triangles = []
  for (let i=glass.start; i<glass.start+glass.count; i+=3) {
    const [a,b,c] = [0,1,2].map(j => point(faces[i+j]))
    const du=b[u]-a[u], dv=b[2]-a[2], eu=c[u]-a[u], ev=c[2]-a[2]
    const det=du*ev-dv*eu
    if (Math.abs(det)>1e-10) triangles.push({a,b,c,du,dv,eu,ev,det})
  }
  return p => {
    for (const {a,b,c,du,dv,eu,ev,det} of triangles) {
      const dx=p[u]-a[u], dz=p[2]-a[2]
      const s=(dx*ev-dz*eu)/det, t=(du*dz-dv*dx)/det
      if (s>=-1e-7 && t>=-1e-7 && s+t<=1.000001)
        return p[axis]-a[axis]-s*(b[axis]-a[axis])-t*(c[axis]-a[axis])
    }
    return Infinity
  }
}

test('AXAL54 blades follow the glass over 650, 400 and 305 mm respectively', () => {
  const front=clearance('windshield',1), rear=clearance('rear-glass',0)
  for (const [label,mm,distance] of [['Driver',650,front],['Passenger',400,front],['Rear',305,rear]]) {
    const rubber=points(parts(label+' wiper wiping edge')[0])
    const edge=rubber.filter(p => Math.abs(distance(p))<.5).sort((a,b) => a[2]-b[2])
    assert(edge.length>=25,label+' contact samples')
    assert(rubber.every(p => distance(p)>-.5 && Number.isFinite(distance(p))),label+' glass clearance')
    let length=0
    for (let i=1; i<edge.length; ++i) length+=Math.hypot(...edge[i].map((v,k) => v-edge[i-1][k]))
    assert(Math.abs(length-mm)<.05,label+' blade arc '+length)
    assert(label==='Passenger' ? edge.at(-1)[2]<0 : edge.at(-1)[2]>0,label+' side')
  }
})

test('A single motor and linkage serve two front pivots, keeping the original rear drive', () => {
  for (const name of ['Front wiper motor','Front wiper gearbox','Front wiper drive link',
    'Front wiper synchronizing link','Front wiper linkage backbone']) parts(name)
  for (const side of ['Driver','Passenger']) {
    for (const name of ['arm','spindle','retaining nut','pivot cap','blade adapter']) parts(side+' wiper '+name)
    const [arm]=parts(side+' wiper arm'), [blade]=parts(side+' wiper wiping edge')
    assert.notDeepEqual(arm.offset,blade.offset)
  }
  assert(!sections.some(s => s.id==='shell' && s.name==='Windshield and cowl' && s.count===600))
  const old = parts('Rear wiper arm and blade',2,'liftgate')
  assert(!old.some(s => s.count===1152),'oversized rear tube was replaced')
  for (const name of ['Wiper motor','Wiper gearbox','Wiper drive spindle','Wiper electrical connector'])
    parts(name,1,'liftgate')
})

test('The RH reservoir uses Pearl’s filler, one pump and three washer outlets', () => {
  const filler = parts('Washer filler neck',2,'bay').flatMap(points)
  parts('Washer filler cap',4,'bay')
  const tank = points(parts('Washer reservoir')[0])
  assert(tank.every(([x,y,z]) => x < -1800 && y < 798 && z < -500))
  const inlet = points(parts('Washer inlet')[0])
  const lowest = p => Math.min(...p.map(v => v[1]))
  const highest = p => Math.max(...p.map(v => v[1]))
  assert(lowest(inlet)<highest(tank) && highest(inlet)>lowest(filler))
  for (const name of ['Washer pump','Washer level switch','Front washer supply',
    'Rear washer supply','Rear washer roof hose','Rear washer cap hose','Rear washer nozzle']) parts(name)
  parts('Washer mounting bolt',3)
  parts('Windshield washer branch',2)
  const nozzles = parts('Windshield washer nozzle',2)
  const sides = nozzles.map(s => Math.sign(points(s)[0][2]))
  assert.equal(sides[0]*sides[1],-1)
})
