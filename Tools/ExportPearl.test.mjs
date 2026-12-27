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
    'suspension', 'wheels', 'brakes', 'lampLeft', 'lampRight', 'moonroof', 'wiring', 'roofWiring'])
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
