// Run with node --test Tools/ExportPearl.test.mjs. No checkout or npm install required.
import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { endianness } from 'node:os'

const asset = ext => readFileSync(new URL('../Content/Pearl/Data/Car.' + ext, import.meta.url))
const { preset, sections, vertices, indices } = JSON.parse(asset('json'))
const bytes = asset('bin')
assert.equal(endianness(), 'LE')
assert.equal(bytes.length, vertices * 24 + indices * 4)
const xyz = new Float32Array(bytes.buffer, bytes.byteOffset, vertices * 6)
const faces = new Uint32Array(bytes.buffer, bytes.byteOffset + vertices * 24, indices)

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
    'wiring', 'roofWiring'])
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
