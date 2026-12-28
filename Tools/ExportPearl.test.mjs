// Run with node --test Tools/ExportPearl.test.mjs. No checkout or npm install required.
import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { endianness } from 'node:os'

const asset = ext => readFileSync(new URL('../Content/Pearl/Data/Car.' + ext, import.meta.url))
const { preset, sections, vertices, indices, detail } = JSON.parse(asset('json'))
const bytes = asset('bin')
assert.equal(endianness(), 'LE')
assert.equal(bytes.length, vertices * 24 + indices * 4)
const xyz = new Float32Array(bytes.buffer, bytes.byteOffset, vertices * 6)
const faces = new Uint32Array(bytes.buffer, bytes.byteOffset + vertices * 24, indices)

test('Detailed mesh preserves picking boundaries and stays inside the binary budget', () => {
  assert(bytes.length < 100*1024*1024)
  assert.equal(sections.length,17654)
  assert.equal(new Set(sections.map(s=>s.id)).size,69)
  assert(detail.sectionsRefined >= 7600 && detail.sourceTriangles < indices/3)
  const f=detail.features
  assert(f.roundedBoxes>4500 && f.turnedProfiles>1700 && f.insetRims>400)
  assert(f.hexChamfers>=618 && f.threadedShanks>=55 && f.pressKnurls>=20 && f.nutBores>=29)
  assert(f.catalogMarks>=12 && f.weldBeads>=6 && f.toolRings>=34 && f.coverReveals>=9)
  let last=-1
  for(const s of sections){
    if(s.turningAxis)assert(Math.abs(Math.hypot(...s.turningAxis)-1)<1e-6)
    const first=last+1
    for(let i=s.start;i<s.start+s.count;i++){
      assert(faces[i]>=first,'shared vertex outside the selection range')
      last=Math.max(last,faces[i])
    }
  }
  assert.equal(last+1,vertices)
})

test('Original Pearl has complete inspection groups and no alternate equipment', () => {
  assert.equal(preset.name, 'Original Pearl')
  assert.equal(preset.build.paint, '#ebebea')
  assert.equal(preset.build.roof, 'none')
  assert.equal(preset.build.hitch, 'none')
  for (const key of ['spoiler', 'sport', 'wheels', 'ditch', 'grille', 'guard'])
    assert.equal(preset.build[key], false)
  const groups = new Set(sections.map(s => s.id))
  for (const id of ['engine', 'powerSplit', 'MG1', 'MG2', 'rear', 'inverter', 'battery', 'cables',
    'suspension', 'strut', 'rearShock', 'rearSpring', 'rearAxle', 'rearFrame', 'rearLinks',
    'steering', 'cooling', 'manifold', 'wheels', 'brakes', 'brakeControl', 'lampLeft', 'lampRight', 'moonroof',
    'wiring', 'roofWiring', 'accelerator', 'hybridControl', 'cabin', 'washers', 'fuel'])
    assert(groups.has(id), id)
  assert(![...groups].some(id => /^(trail|sport|tow|rack|inner|outer|tent|roofkit)/.test(id)))
  const cells = new Set(sections.filter(s => s.id === 'battery' && /^Li-ion cell C\d{3}$/.test(s.name)).map(s => s.name))
  assert.equal(cells.size, 70)
})

test('Original Pearl omits the black roof spoiler but retains the stock liftgate and roof hardware', () => {
  const gate = sections.filter(s => s.id === 'liftgate')
  assert(!sections.some(s => s.finish === 'Gloss black roof spoiler'))
  assert(!gate.some(s => s.name === 'Roof spoiler'))
  assert(gate.some(s => s.name === 'Liftgate roof cap' && s.finish === 'pearl-paint'))
  for (const name of ['Liftgate outer skin', 'High-mounted stop lamp', 'Rear wiper arm and blade'])
    assert(gate.some(s => s.name === name), name)
  for (const id of ['roofRailLeft', 'roofRailRight'])
    assert(sections.some(s => s.id === id), id)
  assert(sections.some(s => s.id === 'frontBumper' && s.name === 'Lower spoiler screw'))
})

test('All faces belong to a valid range and reference finite vertices with unit normals', () => {
  assert(xyz.every(Number.isFinite))
  for (let i = 0; i < xyz.length; i += 6) {
    const length = Math.hypot(xyz[i + 3], xyz[i + 4], xyz[i + 5])
    assert(Math.abs(length - 1) < 1e-6)
  }
  let cursor = 0
  for (const s of sections) {
    assert.equal(s.start, cursor)
    assert(s.count > 0 && s.count % 3 === 0)
    assert(s.name && s.id && s.offset.length === 3 && s.color.length === 3)
    assert([...s.offset, ...s.color, ...(s.emission || [])].every(Number.isFinite))
    assert([s.metal, s.rough, s.opacity].every(x => x >= 0 && x <= 1))
    cursor += s.count
    for (let i = s.start; i < cursor; i++) assert(faces[i] < vertices)
  }
  assert.equal(cursor, indices)
})

function bounds(ranges, spread) {
  const min = [Infinity, Infinity, Infinity]
  const max = [-Infinity, -Infinity, -Infinity]
  for (const { start, count, offset } of ranges) {
    for (let i = start; i < start + count; i++) {
      const v = faces[i] * 6
      for (let j = 0; j < 3; j++) {
        const value = xyz[v + j] + spread * offset[j]
        min[j] = Math.min(value, min[j])
        max[j] = Math.max(value, max[j])
      }
    }
  }
  return { min, max }
}

function parts(id, name, expected) {
  const found = sections.filter(s => s.id === id && s.name === name)
  assert.equal(found.length, expected, id + ' / ' + name)
  return found.sort((a, b) => a.offset[2] - b.offset[2])
}

test('Independent rear springs and shocks have distinct mounts and travel out from each hub', () => {
  const hubs = parts('rearLinks', 'Hub carrier', 2)
  const springs = parts('rearSpring', 'Rear SE coil spring', 2)
  const shocks = parts('rearShock', 'Gas damper', 2)
  const eyes = parts('rearShock', 'Lower shock mount', 2)
  const pins = parts('rearLinks', 'Rear axle carrier pin', 2)
  const seats = parts('rearSpring', 'Rear spring seat', 4)
  const arms = parts('rearLinks', 'Rear lower arm No. 2', 2)
  parts('rearShock', 'Upper shock mount', 2)
  parts('rearShock', 'Upper shock mount bolt', 4)
  parts('rearShock', 'Shock plate washer', 2)
  parts('rearShock', 'Shock carrier pin nut', 2)
  parts('rearLinks', 'Rear lower arm No. 1', 2)
  parts('rearLinks', 'Rear upper control arm', 2)
  parts('rearLinks', 'Trailing arm', 2)
  parts('rearFrame', 'Rear cradle rail', 2)
  parts('rearFrame', 'Anti-roll bar', 1)
  parts('rearAxle', 'Half-shaft', 2)
  for (const i of [0, 1]) {
    const side = i ? 1 : -1
    const eye = bounds([eyes[i]], 0), pin = bounds([pins[i]], 0)
    for (const axis of [0, 1]) {
      const center = box => (box.min[axis] + box.max[axis]) / 2
      assert(Math.abs(center(eye) - center(pin)) < 0.001)
    }
    assert(pin.min[2] < eye.min[2] && pin.max[2] > eye.max[2])
    const base = bounds(seats.slice(i * 2, i * 2 + 2), 0)
    assert(Math.abs(base.min[1] - bounds([arms[i]], 0).max[1]) < 0.001)
    assert(side * springs[i].offset[2] > side * hubs[i].offset[2])
    assert(side * shocks[i].offset[2] > side * springs[i].offset[2])
    for (const spread of [0, 0.5, 1]) {
      const spring = bounds([springs[i]], spread), shock = bounds([shocks[i]], spread)
      assert(i ? shock.min[2] > spring.max[2] : shock.max[2] < spring.min[2])
    }
  }
})

test('Rear bridge and pressings clear the barrel and remain attached to both cradle rails', () => {
  const aft = name => sections.filter(s => s.id === 'rearFrame' && s.name === name && bounds([s],0).min[0] > 1.5)
  const [bridge] = aft('Crossmember'), ribs = aft('Pressed strengthening rib')
  assert.equal(ribs.length, 4)
  const rails = parts('rearFrame','Rear cradle rail',2)
  const shell = bounds(parts('rear','Motor barrel',1),0)
  const axisX = (shell.min[0]+shell.max[0])/2, axisY = (shell.min[1]+shell.max[1])/2
  // Bound each individual face rather than the whole swept stamping. The
  // end bells, casting ribs and studs all fit the 128 mm radial envelope.
  for (const s of [bridge,...ribs]) {
    for (let i=s.start; i<s.start+s.count; i+=3) {
      const triangle = {start:i,count:3,offset:s.offset}
      for (let k=0; k<=40; k++) {
        const t = k/40, u = Math.max(0,(t-.6)/.4)
        const axial = u*u*(3-2*u)
        const {min,max} = bounds([triangle],t)
        if (min[2] > -.007-.637*axial || max[2] < -.21-.742*axial) continue
        const dx = Math.max(0,min[0]-axisX-.045*t)
        const dy = Math.max(0,axisY-.483*t-max[1])
        assert(Math.hypot(dx,dy) > .128, s.name + ' at ' + t)
      }
    }
  }
  for (const side of [-1,1]) {
    const end = bounds([rails[side<0?0:1]],0)
    const touches = faces.subarray(bridge.start,bridge.start+bridge.count).some(idx =>
      [0,1,2].every(j => xyz[6*idx+j] >= end.min[j] && xyz[6*idx+j] <= end.max[j]))
    assert(touches)
  }
})

test('Rear reduction gear teeth clear the mating flanks through a pitch cycle', () => {
  const tau = Math.PI*2
  const gear = (teeth,x,bore) => {
    const [s] = parts('rear','Reduction gear · ' + teeth + 'T',1)
    const edges = []
    for (let k=s.start; k<s.start+s.count; k+=3) {
      const tri = [0,1,2].map(i=>6*faces[k+i])
      const high = Math.max(...tri.map(i=>xyz[i+2]))
      const top = tri.filter(i=>xyz[i+2]===high)
      if (top.length!==2) continue
      const edge = top.map(i=>[xyz[i]*1000-x,xyz[i+1]*1000-364])
      if (Math.hypot(...edge[0])>bore+.1) edges.push(edge)
    }
    return {x,teeth,edges}
  }
  function gap(a,b,turn) {
    const spin = tau*turn/a.teeth, mate = -tau*turn/b.teeth
    let clearance = Infinity
    const facesLeft = a.x>b.x
    const near = (x,y,left) => Math.abs(y)<25 && (x<0)===left
    const edges = b.edges.filter(([[x,y]])=>near(x,y,!facesLeft))
    for (const [[x,y]] of a.edges) {
      if (!near(x,y,facesLeft)) continue
      const u = a.x-b.x + x*Math.cos(spin)-y*Math.sin(spin)
      const v = x*Math.sin(spin)+y*Math.cos(spin)
      const px = u*Math.cos(mate)+v*Math.sin(mate), py = -u*Math.sin(mate)+v*Math.cos(mate)
      if (Math.abs(py)>20) continue
      for (const [[x1,y1],[x2,y2]] of edges) {
        const p = x1*py-y1*px, q = x2*py-y2*px
        if (p*q>0 || p===q) continue
        const w = p/(p-q)
        clearance = Math.min(clearance,Math.hypot(px,py)-Math.hypot(x1+(x2-x1)*w,y1+(y2-y1)*w))
      }
    }
    return clearance
  }
  const counter = 1345 + Math.hypot(101,46), motor = 1345 + Math.hypot(165,75)
  for (const [left,right] of [[gear(71,1345,69),gear(18,counter,13)],
      [gear(41,counter,13),gear(15,motor,10)]]) {
    for (let i=0; i<=60; i++) {
      const mm = Math.min(gap(left,right,i/60), gap(right,left,-i/60))
      assert(mm>0 && mm<1, left.teeth + 'T at ' + i + ' gap ' + mm)
    }
  }
})

test('MacPherson stacks, wishbones and the front crossmember remain ahead of the cabin', () => {
  for (const name of ['Front strut body', 'Front strut piston rod', 'SE front coil',
    'Front spring perch', 'Front strut support bearing', 'Front strut mount'])
    assert(bounds(parts('strut', name, 2), 0).max[0] < -1)
  parts('strut', 'Strut tower stud', 6)
  parts('strut', 'Strut to knuckle bolt', 4)
  parts('suspension', 'Front lower wishbone', 2)
  parts('suspension', 'Front crossmember rail', 2)
  parts('suspension', 'Anti-roll bar', 1)
  assert(bounds(sections.filter(s => s.id === 'suspension'), 0).max[0] < 0)
})

test('Steering and engine detail groups have named components for inspection and motion', () => {
  parts('shell', 'Steering wheel', 46)
  parts('steering', 'Steering rack', 1)
  parts('steering', 'Steering input shaft', 1)
  parts('steering', 'Tie rod end', 2)
  parts('manifold', 'Intake runner coupler', 4)
  parts('manifold', 'Exhaust runner', 4)
  for (const name of ['Exhaust collector', 'Downpipe flange', 'Fuel rail']) parts('manifold', name, 1)
  parts('cooling', 'Radiator fan blade', 7)
  for (const name of ['Engine radiator core', 'A/C condenser core', 'Upper radiator hose', 'Lower radiator hose'])
    parts('cooling', name, 1)
})

test('XA50 heel mount and A65 circuits are separate from the brake and terminate at A29', () => {
  const check = (name,n=1) => parts('accelerator',name,n)
  check('Base bolt head',2)
  check('Heel cover claw',4)
  check('Sensor nut',3)
  check('Hall sensor VPA')
  check('Hall sensor VPA2')
  const pedal = bounds(check('Tread rubber'),0)
  const pad = bounds(parts('brakeControl','Brake pedal pad',2),0)
  assert(pedal.max[2] < pad.min[2] && pedal.min[1] < pad.min[1])
  const heel = bounds(check('Heel hinge'),0)
  const pin = bounds(check('Rocker spindle'),0)
  const tip = bounds(check('Rocker follower'),0)
  const mounts = [[heel,-650,454],[pin,-828,716],[tip,-734.203846,558.185951]]
  for (const [box,x,y] of mounts) for (const [axis,mm] of [x,y].entries())
    assert(Math.abs((box.min[axis]+box.max[axis])*500-mm)<.001)
  const circuits = [['VCP2',26],['EPA2',25],['VPA2',38],['VCPA',24],['EPA',37],['VPA',36]]
  for(const [i,[signal,p]] of circuits.entries()){
    check('A65 pin '+(i+1))
    const wire = check('A65 '+signal)
    const loom = parts('hybridControl','Accelerator loom '+signal+' to A29-'+p,1)
    assert.deepEqual(wire[0].offset,loom[0].offset)
    assert.deepEqual(wire[0].color,loom[0].color)
    assert(Math.abs(bounds(wire,0).max[1]-bounds(loom,0).min[1])<.00001)
    parts('hybridControl','A29 terminal '+p,1)
  }
  for (const plug of ['A29','A30','A31']) {
    // Two latch rails, nose and plug body must move as a single connector.
    const pieces=parts('hybridControl','Hybrid ECU connector '+plug,4)
    for(const range of pieces) assert.deepEqual(range.offset,pieces[0].offset)
  }
})

test('Steering has one rigid wheel, two crosses and four gear mounts', () => {
  const rim = parts('shell','Steering wheel',46)
  for(const range of rim) assert.deepEqual(range.offset,rim[0].offset)
  const check = (name,n=1)=>parts('steering',name,n)
  for (const label of ['Upper cross centre','Lower cross centre','Intermediate inner shaft',
    'Intermediate sliding sleeve','Column bolt clamp','Rack shell heat insulator 45319']) check(label)
  check('Steering intermediate shaft',0)
  check('Column seal mounting bolt',3)
  for (const label of ['Rack lower mounting bolt','Rack upper flange washer','Rack upper locknut']) check(label,4)
  for (const label of ['Column mounting nut','Rack shell shield screw','Rack boot band 45535D',
    'Rack end spring clip 45535B','Tie joint cotter pin','Tie joint castle nut 45046A']) check(label,2)
  for(const boot of check('Steering rack boot fold',2)){
    const {min,max}=bounds([boot],0)
    const [a,b]=[Math.abs(min[2]),Math.abs(max[2])].sort((x,y)=>x-y)
    assert(Math.abs(a-.336)<1e-6 && Math.abs(b-.446)<1e-6)
  }
})

test('Engine coolant has a separate pump, thermostat and heater shutoff valve', () => {
  const check = (name,n=1)=>parts('cooling',name,n)
  check('Water pump block mounting bolt',4)
  check('Water pump C23 terminal',6)
  check('Thermostat mounting bolt',2)
  check('Flow shutting valve')
  check('Water bypass hose No. 7')
  const [core] = check('Cabin heater core')
  const headers = check('Cabin heater header',2)
  for (const direction of ['inlet','return']) {
    const [pipe] = check('Cabin heater ' + direction + ' pipe')
    assert.deepEqual(pipe.offset, core.offset)
    const route = bounds([pipe],0)
    assert(route.min[0] < -1.25)
    assert(headers.some(header => {
      const b = bounds([header],0)
      return b.min.every((value,i) => value <= route.max[i] && b.max[i] >= route.min[i])
    }))
  }
  check('Cabin heater hose clip',2)
  const rotor = check('Water pump rotor shaft')[0]
  for(const blade of check('Water pump rotor swept vane',7)) assert.deepEqual(blade.offset,rotor.offset)
  const {min,max}=bounds([rotor],0)
  assert(Math.abs(min[0]+max[0]+3.514)<1e-5 && Math.abs(min[1]+max[1]-1.266)<1e-5)
})

test('Cabin has a two-port rear console, center belt, and roof lamp above the bench', () => {
  parts('shell', 'Front pillar restraint', 26)
  parts('shell', 'Center console rear', 27)
  const ports = parts('cabin', 'Rear USB-C charging port', 2)
  const [lamp] = parts('cabin', 'Rear dome lamp lens', 1)
  const [belt] = parts('cabin', 'Rear center shoulder belt', 1)
  const [guide] = parts('cabin', 'Center belt shoulder guide', 1)
  assert.deepEqual(belt.offset, guide.offset)
  const lower = bounds(ports,0), middle = bounds([belt],0), top = bounds([lamp],0)
  assert(lower.min[2] < 0 && lower.max[2] > 0)
  assert(lower.max[0] < middle.min[0] && middle.max[1] < top.min[1])
  assert(top.min[1] > 1.6 && top.max[1] < 1.62)
  assert(Math.abs(belt.offset[1] - 1.25296) < .001)
  assert(lamp.offset[1] > belt.offset[1])
})

test('Both D-4S injector sets line up with the four cylinder centers', () => {
  const ports = parts('manifold', 'Port injector', 4)
  const direct = parts('fuel', 'Direct injector', 4)
  for (const group of [ports,direct]) {
    const positions = group.map(part => {
      const b = bounds([part],0)
      return Math.round((b.max[2]+b.min[2])*500)
    })
    assert.deepEqual(positions.sort((a,b) => a-b),[-295,-195,-95,5])
  }
  for (const name of ['High pressure fuel pump','High pressure fuel pipe','Direct injection rail',
    'Direct rail pressure sensor','Low pressure fuel feed','Port rail supply branch']) parts('fuel', name, 1)
})

test('Brake control has two circuits and four separate corner connections', () => {
  for (const n of [1, 2]) parts('brakeControl', 'Master circuit ' + n, 1)
  for (const corner of ['Front LH', 'Front RH', 'Rear LH', 'Rear RH']) {
    for (const connection of ['brake tube', 'flex hose', 'wheel speed lead', 'speed pickup'])
      parts('brakeControl', corner + ' ' + connection, 1)
  }
})

test('U.S. Hybrid SE track and wheelbase preserve the mating faces at all four corners', () => {
  // Measure the actual exported faces, independent of exporter correction constants.
  const near = (value, target) => assert(Math.abs(value - target) < 0.00001, value + ' vs ' + target)
  for (const side of [-1, 1]) for (const front of [true, false]) {
    const corner = (front ? 'Front ' : 'Rear ') + (side > 0 ? 'LH' : 'RH')
    const halfTrack = front ? 0.800 : 0.8095
    function part(name) {
      const found = sections.filter(s => s.name === name).map(s => bounds([s], 0))
        .filter(({ min, max }) => (max[0] < 0) === front && Math.sign(min[2]) === side)
      assert.equal(found.length, 1, corner + ' ' + name)
      const { min, max } = found[0]
      const center = min.map((v, i) => (v + max[i]) / 2)
      return { center, inside: Math.min(Math.abs(min[2]), Math.abs(max[2])),
        outside: Math.max(Math.abs(min[2]), Math.abs(max[2])) }
    }
    const tire = part('All-terrain tread and casing')
    const rim = part('Black alloy')
    const disc = part(front ? 'Front brake disc · 305 mm' : 'Rear brake disc · 281 mm')
    const bearing = part('Wheel bearing')
    const carrier = part('Bearing carrier')
    const flange = part('Hub flange')
    const stub = part('Axle stub')
    for (const p of [tire, rim, bearing, carrier, flange, stub, disc]) {
      near(p.center[0], front ? -1.345 : 1.345)
      near(p.center[1], 0.364)
    }
    near(tire.center[2], side * halfTrack)
    near(carrier.inside, 0.714)
    near(carrier.outside, bearing.inside)
    near(bearing.outside, flange.inside)
    near(flange.outside + 0.012, disc.outside)
    near(disc.outside, rim.inside)
    near(rim.inside, halfTrack + 0.030)
    assert(part('Outer CV joint').outside > stub.inside)
    assert(part('Hub carrier').outside > carrier.inside)
    assert(part(corner + ' speed pickup').outside < bearing.inside)
    if (front) assert(part('Front spring perch').outside < tire.inside)
  }
})

test('Travel preserves the source coordinate frame and exposes the lower assemblies', () => {
  const home = bounds(sections, 0)
  const open = bounds(sections, 1)
  assert(Math.abs(home.min[1]) < 0.001)
  assert(Math.abs(home.max[0] - home.min[0] - 4.635) < 0.005)
  assert(Math.abs(home.max[1] - 1.755) < 0.005)
  assert(open.min[1] < -1.6 && open.max[1] > 4)
  assert(open.min[2] < -2.9 && open.max[2] > 2.9)
  assert(open.min[0] < -4.3 && open.max[0] > 4.1)
})

test('Four stock piston crowns span the transverse crankshaft at the expected phase', () => {
  const crowns = sections.filter(s => s.id === 'engine' && s.name === 'Piston crown')
  const centres = crowns.map(s => {
    const { min, max } = bounds([s], 0)
    return min.map((v, i) => Math.round((v + max[i]) * 500))
  }).sort((a, b) => a[2] - b[2])
  assert.deepEqual(centres, [[-1583, 753, -295], [-1583, 649, -195], [-1583, 649, -95], [-1583, 753, 5]])
})
