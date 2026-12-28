import { test } from 'node:test'
import assert from 'node:assert/strict'
import { mkdtempSync, readFileSync, rmSync } from 'node:fs'
import { join } from 'node:path'
import { tmpdir } from 'node:os'
import { exportNanite } from './ExportNanite.mjs'

const load = ext => readFileSync(new URL('../Content/Pearl/Data/Car.'+ext,import.meta.url))
const pack=JSON.parse(load('json'))

function output(t) {
  const scratch=mkdtempSync(join(tmpdir(),'pearl-static-'))
  t.after(()=>rmSync(scratch,{recursive:true,force:true}))
  return join(scratch,'PearlCheck')
}

function readMesh(out,record) {
  const bytes=readFileSync(join(out,record.file))
  assert.equal(bytes.toString('ascii',0,4),'glTF')
  assert.equal(bytes.readUInt32LE(4),2)
  assert.equal(bytes.readUInt32LE(8),bytes.length)
  const end=20+bytes.readUInt32LE(12)
  assert.equal(end%4,0)
  assert.equal(bytes.toString('ascii',16,20),'JSON')
  assert.equal(bytes.readUInt32LE(end),bytes.length-end-8)
  assert.equal(bytes.toString('ascii',end+4,end+7),'BIN')
  const data=JSON.parse(bytes.toString('utf8',20,end))
  assert.equal(data.buffers[0].byteLength,bytes.length-end-8)
  const read = i => {
    const accessor=data.accessors[i], view=data.bufferViews[accessor.bufferView]
    const size={SCALAR:1,VEC2:2,VEC3:3,VEC4:4}[accessor.type]
    assert.equal(accessor.count*size*4,view.byteLength)
    const Type=accessor.componentType===5125?Uint32Array:Float32Array
    return new Type(bytes.buffer,bytes.byteOffset+end+8+view.byteOffset,view.byteLength/4)
  }
  let triangles=0
  const groups=data.meshes[0].primitives.map(p=>{
    const faces=read(p.indices), vertices=read(p.attributes.POSITION)
    const normals=read(p.attributes.NORMAL), tangents=read(p.attributes.TANGENT)
    assert.equal(p.mode,4)
    assert.equal(faces.length%3,0)
    assert.equal(vertices.length,normals.length)
    assert.equal(tangents.length/4,vertices.length/3)
    const uv=read(p.attributes.TEXCOORD_0)
    assert.equal(uv.length/2,vertices.length/3)
    for(let i=0;i<faces.length;i+=3) {
      const a=faces[i]*2,b=faces[i+1]*2,c=faces[i+2]*2
      const det=(uv[b]-uv[a])*(uv[c+1]-uv[a+1])-(uv[b+1]-uv[a+1])*(uv[c]-uv[a])
      assert(Math.abs(det)>1e-14,'collapsed UV triangle')
    }
    assert(faces.every(i=>i*3+2<vertices.length))
    for(let i=0,j=0;i<vertices.length;i+=3,j+=4) {
      assert(Math.abs(Math.hypot(tangents[j],tangents[j+1],tangents[j+2])-1)<1e-6)
      assert.equal(Math.abs(tangents[j+3]),1)
      assert(Math.abs(Math.hypot(normals[i],normals[i+1],normals[i+2])-1)<1e-6)
      assert(Math.abs(normals[i]*tangents[j]+normals[i+1]*tangents[j+1]+normals[i+2]*tangents[j+2])<1e-6)
    }
    triangles+=faces.length/3
    return {faces,vertices,material:data.materials[p.material].pbrMetallicRoughness}
  })
  assert.equal(groups.length,record.materials)
  assert.equal(triangles,record.triangles)
  return groups
}

test('Mechanical export keeps every assembly independent with usable UVs',t=>{
  const out=output(t)
  const {meshes,skipped}=exportNanite({mechanical:true,out})
  assert.equal(meshes.length,46)
  assert.equal(skipped.length,0)
  for(const m of meshes) {
    assert(m.ranges.every(r=>r.source.id===m.group))
    readMesh(out,m)
  }
})

test('Opaque strut GLB round trips all source ranges in Unreal centimetres',t=>{
  const out=output(t), src=load('bin')
  const expected=exportNanite({id:'strut',out})
  const manifest=JSON.parse(readFileSync(join(out,'assembly.json'),'utf8'))
  assert.deepEqual(manifest,JSON.parse(JSON.stringify(expected)))
  assert.equal(manifest.meshes.length,1)
  const [mesh]=manifest.meshes, groups=readMesh(out,mesh)
  assert.equal(mesh.ranges.length,pack.sections.filter(s=>s.id==='strut').length)
  assert.deepEqual(manifest.skipped,[])
  const offsets=groups.map(()=>0)
  for(const r of mesh.ranges){
    const {faces,vertices,material}=groups[r.primitive]
    assert.deepEqual(r.source,pack.sections[r.sectionIndex])
    assert.equal(material.metallicFactor,r.source.metal)
    assert.equal(material.roughnessFactor,r.source.rough)
    assert.deepEqual(material.baseColorFactor,[...r.source.color,1])
    assert.equal(offsets[r.primitive],r.firstIndex)
    offsets[r.primitive]+=r.indexCount
    // Compare actual source coordinates and the assembled glTF extent.
    const min=[Infinity,Infinity,Infinity], max=min.map(()=>-Infinity)
    for(let j=r.source.start;j<r.source.start+r.source.count;++j) {
      const i=src.readUInt32LE(pack.vertices*24+j*4)*24
      const v=[-src.readFloatLE(i),-src.readFloatLE(i+8),src.readFloatLE(i+4)]
      for(let k=0;k<3;k++) {
        min[k]=Math.min(min[k],100*v[k])
        max[k]=Math.max(max[k],100*v[k])
      }
    }
    const lo=[Infinity,Infinity,Infinity], hi=lo.map(()=>-Infinity)
    for(let j=r.firstIndex;j<r.firstIndex+r.indexCount;j++) {
      const i=3*faces[j]
      const local=[vertices[i],vertices[i+2],vertices[i+1]]
      for(let k=0;k<3;k++) {
        const cm=mesh.originCm[k]+100*local[k]
        lo[k]=Math.min(lo[k],cm)
        hi[k]=Math.max(hi[k],cm)
      }
    }
    for(let k=0;k<3;k++){
      assert(Math.abs(lo[k]-min[k])<.00005)
      assert(Math.abs(hi[k]-max[k])<.00005)
    }
  }
  assert.deepEqual(offsets,groups.map(g=>g.faces.length))
  assert.throws(()=>exportNanite({id:'strut',out}),/EEXIST/)
})

test('Split export preserves individual bind centres and explosion vectors',t=>{
  const out=output(t)
  const {meshes}=exportNanite({id:'strut',name:'Front strut body',out,split:true})
  assert.equal(meshes.length,2)
  assert.notEqual(meshes[0].file,meshes[1].file)
  assert(meshes[0].originCm[1]*meshes[1].originCm[1]<0)
  for(const m of meshes) {
    readMesh(out,m)
    assert.equal(m.ranges.length,1)
    const [r]=m.ranges, [x,y,z]=r.source.offset
    assert.deepEqual(r.explodeCm,[-100*x,-100*z,100*y])
  }
})

test('Translucent glass and missing names cannot silently become opaque assets',t=>{
  const out=output(t)
  assert.throws(()=>exportNanite({id:'strut',name:'unknown',out}),/No opaque/)
  assert.throws(()=>exportNanite({id:'frontRight',name:'Front passenger door · Sliding window glass',out}),/No opaque/)
  const mixed=exportNanite({id:'shell',name:'Windshield and mirror',out})
  assert(mixed.skipped.some(r=>r.reason==='translucent'))
  assert(mixed.meshes[0].ranges.every(r=>r.source.opacity===1))
})
