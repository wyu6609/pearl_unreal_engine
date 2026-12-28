import { execFileSync } from 'node:child_process'
import assert from 'node:assert/strict'
import { existsSync, mkdirSync } from 'node:fs'
import { writeDetailPack } from './DetailPack.mjs'
import { dirname, resolve } from 'node:path'
import { fileURLToPath, pathToFileURL } from 'node:url'
import { registerHooks } from 'node:module'
import { endianness } from 'node:os'
import { prepareSuspension, addSuspension } from './Suspension.mjs'
import { addEngineCoolant } from './EngineCoolant.mjs'
import { addEngineDetails } from './EngineDetails.mjs'
import { addSteeringColumn } from './SteeringColumn.mjs'
import { addSteeringDetails } from './SteeringDetails.mjs'
import { addAccelerator } from './Accelerator.mjs'
import { addHybridController } from './HybridController.mjs'
import { addCabinDetails } from './CabinDetails.mjs'
import { addFuelDetails } from './FuelDetails.mjs'
import { prepareExterior, addExteriorDetails } from './ExteriorDetails.mjs'
import { addBrakeDetails } from './BrakeDetails.mjs'
import { trackCorrection } from './Dimensions.mjs'

const repo = process.argv[2]
if (!repo) throw new Error('Usage: node Tools/ExportPearl.mjs <pearl-garage checkout with npm ci>')
const revision = '9082d7e3a9ee66c4d6d35e8b98d2ea5654bc35f9'
const git = (...args) => execFileSync('git', args, { cwd: repo, encoding: 'utf8' }).trim()
assert.equal(git('rev-parse', 'HEAD'), revision, 'Use the pinned Pearl Garage source revision')
assert.equal(git('status', '--porcelain', '--', 'src'), '', 'Pearl Garage source has local edits')
const load = path => import(pathToFileURL(resolve(repo, path)))
// Source modules are also loaded by Vite, which resolves extensionless JS imports.
registerHooks({
  // The Garage batches the dash on construction. Remove its solid column
  // before batching so the hollow shroud can open. Leave the stalks in place.
  load(url, context, next) {
    const mod = next(url,context)
    if (url !== pathToFileURL(resolve(repo,'src/model/dashboard.js')).href) return mod
    const stub = 'knob(rubber, ...p(0, 0, -0.107), 0.064, 0.169, tilt)'
    const source = Buffer.from(mod.source).toString('utf8')
    assert.equal(source.split(stub).length,2,'Garage steering column placeholder changed')
    return {...mod, source:source.replace(stub,'')}
  },
  resolve(specifier, context, next) {
    if (specifier.startsWith('.') && context.parentURL && !/\.\w+$/.test(specifier)) {
      const file = new URL(specifier + '.js', context.parentURL)
      if (existsSync(file)) return next(file.href, context)
    }
    return next(specifier, context)
  }
})

// Dashboard and plate texture factories run during construction. No browser, UI,
// private plate text or raster decals are needed in the geometry export.
const context = new Proxy({}, { get: (_, key) => key === 'measureText'
  ? text => ({ width: String(text).length * 8 })
  : () => context })
globalThis.document = {
  createElement(tag) {
    assert.equal(tag, 'canvas')
    return { getContext: () => context }
  }
}
globalThis.Path2D = class {}

const T = await load('node_modules/three/build/three.module.js')
const { makePearl } = await load('src/model/body.js')
const { makeBodyPaint } = await load('src/model/bodyPaint.js')
const { rig } = await load('src/model/articulation.js')
const { indexParts } = await load('src/model/indexedParts.js')
const { makeWheels } = await load('src/pearlWheels.js')
const { makeExploded } = await load('src/model/exploded.js')
const { buildPresets, normalizeBuild } = await load('src/builds.js')
const { cargoPose } = await load('src/model/spareBay.js')
const preset = buildPresets.find(p => p.name === 'Original Pearl')
assert.deepEqual(preset.build, normalizeBuild())

// Match src/scene.js: capture original body children before attaching effects
// and occupants. Restore closed panels, full-detail wheels and the engine bay.
const { body, ensureEngine } = makePearl({ deferEngine: true })
indexParts(body)
const parts = body.children.slice()
const pose = rig(body)
const paint = makeBodyPaint(body, () => {})
paint.setPaint(preset.build.paint)
indexParts(ensureEngine())
pose({})
body.getObjectByName('engine-bay').visible = true
body.getObjectByName('steering-wheel')?.traverse(m => { if (m.isMesh) m.name = 'Steering wheel' })
const view = makeExploded(parts, makeWheels(), null, null, paint.tint)
view.root.updateMatrixWorld(true)
// The base liftgate carries an optional black overlay. The garage hides it at
// runtime, but makeExploded still emits it as a separate material batch.
const stock = view.root.children.filter(item => {
  const { ranges } = item.userData
  if (!ranges) return false
  if (preset.build.spoiler || item.name !== 'liftgate' || item.material.name !== 'Gloss black roof spoiler') return true
  assert(ranges.every(r => r.name === 'Roof spoiler'), 'Unexpected parts in the optional spoiler batch')
  return false
})
// Rebuild the short hub as a stepped shaft, with a pilot inside the
// damper bore. Its shoulder meets the carrier. These are schematic mm.
const batches = prepareSuspension(T, prepareExterior(T, stock))
const additions = new T.Group()
const input = new T.Group()
input.name = 'powerSplit'
const profile = [[0,79.5],[17.9,79.5],[17.9,106.5],[22,106.5],[24,108],[24,128],[22,130],[0,130]]
const shaft = new T.Mesh(new T.LatheGeometry(profile.map(p => new T.Vector2(...p)),96)
  .rotateX(Math.PI/2).translate(-1583,511,0).scale(.001,.001,.001),
  new T.MeshStandardMaterial({color:0x677785, metalness:.56, roughness:.28}))
shaft.name = 'Input hub'
shaft.userData.offset = [.222,-.617,.042]
input.add(shaft)
additions.add(input)
addSuspension(T, additions)
addEngineDetails(T, additions)
addEngineCoolant(T, additions)
addSteeringColumn(T, additions)
addSteeringDetails(T, additions)
addBrakeDetails(T, additions)
addAccelerator(T, additions)
addHybridController(T, additions)
addCabinDetails(T, additions)
addFuelDetails(T, additions)
addExteriorDetails(T, additions)
additions.updateMatrixWorld(true)
for (const group of additions.children) {
  group.traverse(mesh => {
    if (!mesh.isMesh) return
    const { geometry, material, matrixWorld } = mesh
    const end = geometry.attributes.position.count
    const until = geometry.index?.count ?? end
    const range = { name: mesh.name, first: 0, end, indexStart: 0, until, offset: mesh.userData.offset }
    assert(range.name && range.offset?.length === 3)
    batches.push({ name: group.name, geometry, material, matrixWorld, userData: { ranges: [range] } })
  })
}
const total = f => batches.reduce((sum, item) => sum + f(item), 0)
const vertices = total(m => m.geometry.attributes.position.count)
const indices = total(m => m.geometry.index?.count ?? m.geometry.attributes.position.count)
const size = vertices * 24 + indices * 4
console.log(preset, { vertices, indices, size, batches: batches.length, ranges: total(m => m.userData.ranges.length) })

assert.equal(endianness(), 'LE')
assert(size < 95e6 && indices % 3 === 0)
const data = new ArrayBuffer(size)
const xyz = new Float32Array(data, 0, vertices * 6)
const faces = new Uint32Array(data, vertices * 24, indices)
const sections = []
const point = new T.Vector3()
const n = new T.Vector3()
const vertex = new T.Color()
const closed = new T.Box3()
const opened = new T.Box3()
const trim = a => a.map(value => +value.toFixed(7))
let base = 0, cursor = 0

// Replace the few canvas and view-dependent shader materials with untextured
// PBR equivalents. Preserve physical lens, mirror, upholstery and plate meshes.
function finish(material) {
  const { name, map } = material
  const result = {
    color: material.color?.clone() ?? new T.Color(),
    metal: material.metalness ?? 0,
    rough: material.roughness ?? 0.46,
    opacity: material.opacity,
  }
  if (name === 'rear-facing-mirror') {
    result.color.setHex(0xacb8c5)
    result.metal = 0.93
    result.rough = 0.075
  } else if (name === 'pearl-projector') {
    result.color.setHex(0x7390ae)
    result.metal = 0.66
    result.rough = 0.09
  } else if (map?.isDataTexture) {
    const { data } = map.image
    result.color.setRGB(0, 0, 0)
    for (let i = 0; i < data.length; i += 4) {
      vertex.setRGB(data[i] / 255, data[i + 1] / 255, data[i + 2] / 255, map.colorSpace)
      result.color.add(vertex)
    }
    result.color.multiplyScalar(4 / data.length)
  } else if (map?.isCanvasTexture) {
    const plate = map.image.width === 1024
    result.color.setHex(plate ? (map.image.height === 512 ? 0xe0dab6 : 0xa4212a) : 0x121922)
  }
  if (name) result.finish = name
  if (material.emissive && material.emissiveIntensity && material.emissive.getHex()) {
    result.emission = trim(material.emissive.clone().multiplyScalar(material.emissiveIntensity).toArray())
  }
  return result
}

for (const mesh of batches) {
  const { name: id, geometry, matrixWorld, userData: { ranges, cargo } } = mesh
  const mat = finish(mesh.material)
  if (!geometry.attributes.normal) geometry.computeVertexNormals()
  const { position, normal, color } = geometry.attributes
  const normalMatrix = new T.Matrix3().getNormalMatrix(matrixWorld)
  // Preserve the original winding. No negative scale is present in Original Pearl.
  assert(matrixWorld.determinant() > 0)
  const cargoShift = new T.Vector3()
  const deck = new T.Matrix4()
  if (cargo) {
    cargoPose(id, 1, cargoShift, deck, true)
    // The dry cargo deck hinges in the garage. Export a rigid translation
    // taking its centre to the same final position as the hinged panel.
    if (id === 'cargoDeck') {
      const centre = new T.Vector3(1.629, 0.740, 0)
      cargoShift.copy(centre).applyMatrix4(deck).sub(centre)
    }
  }
  const start = cursor
  for (const range of ranges) {
    const { first, end, indexStart, until, name } = range
    assert.equal(start + indexStart, cursor)
    assert(until > indexStart && (until - indexStart) % 3 === 0 && end > first)
    // The Garage rim is segmented. Keep every spoke and grip on the hub in flight.
    const move = name === 'Steering wheel' ? [-.22,1.07,.03152] : range.offset
    const delta = new T.Vector3().fromArray(move).add(cargoShift)
    const correct = trackCorrection(id, name)
    // The source journal ends 6.5 mm short of the damper and the pins
    // end 2 mm short of the carrier. Keep existing animation pivots (metres).
    const carrierPin = id === 'powerSplit' && name === 'Carrier pin'
    const journal = id === 'engine' && name === 'Main journal'
    // Garage groups front pillar belts with the bench and the rear vents
    // with the dashboard. Split by actual bind-pose extent, before batching.
    const bounds = id === 'shell' && (name === 'Rear seat' || name === 'Dashboard and console')
      ? new T.Box3() : null
    const rgb = new T.Color(0, 0, 0)
    for (let i = first; i < end; i++) {
      point.fromBufferAttribute(position, i).applyMatrix4(matrixWorld)
      n.fromBufferAttribute(normal, i).applyNormalMatrix(normalMatrix)
      // Unused pole vertices and zero-area seam triangles need a unit normal too.
      if (!n.lengthSq()) n.set(0, 1, 0)
      if (correct) correct(point, n)
      if (journal && point.z > .0729) point.z = .0795
      if (carrierPin && point.z < .13) point.z = .127
      point.toArray(xyz, (base + i) * 6)
      n.toArray(xyz, (base + i) * 6 + 3)
      bounds?.expandByPoint(point)
      closed.expandByPoint(point)
      opened.expandByPoint(point.add(delta))
      if (color) rgb.add(vertex.fromBufferAttribute(color, i))
    }
    if (color) rgb.multiplyScalar(1 / (end - first)).multiply(mat.color)
    else rgb.copy(mat.color)
    let label = name
    if (bounds && name === 'Rear seat' && bounds.max.x < .32) label = 'Front pillar restraint'
    if (bounds && name === 'Dashboard and console' && bounds.max.x > .14) label = 'Center console rear'
    sections.push({
      id, name: label, start: cursor, count: until - indexStart, offset: trim(delta.toArray()),
      ...mat, color: trim(rgb.toArray()),
    })
    for (let i = indexStart; i < until; i++) {
      const v = geometry.index ? geometry.index.getX(i) : i
      assert(v >= first && v < end)
      faces[cursor++] = base + v
    }
  }
  base += position.count
}

assert.equal(base, vertices)
assert.equal(cursor, indices)
assert(xyz.every(Number.isFinite))
assert(sections.every(s => s.name && [...s.color, ...s.offset, s.metal, s.rough, s.opacity].every(Number.isFinite)))
const groups = new Set(sections.map(s => s.id))
assert(['powerSplit', 'engine', 'MG1', 'MG2', 'battery', 'rear', 'wheels', 'roofSkin', 'moonroof']
  .every(id => groups.has(id)))
assert(![...groups].some(id => /^(trail|sport|tow|rack|inner|outer|tent|roofkit)/.test(id)))
assert.equal(sections.filter(s => s.name === 'Piston crown').length, 4)
assert.equal(new Set(sections.filter(s => /^Li-ion cell C\d{3}$/.test(s.name)).map(s => s.name)).size, 70)
const output = resolve(dirname(fileURLToPath(import.meta.url)), '../Content/Pearl/Data')
mkdirSync(output, { recursive: true })
const manifest = { revision, preset, vertices, indices, sections }
writeDetailPack(output, manifest, xyz, faces)
console.log({ groups: groups.size, closed, opened })
