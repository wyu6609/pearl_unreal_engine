// Export indexed, opaque Pearl ranges to glTF for the UE Interchange importer.
// Keep the runtime pack read-only. No Three.js or Garage checkout required.
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs'
import { basename, join, resolve } from 'node:path'
import { fileURLToPath } from 'node:url'
import { parseArgs } from 'node:util'
import { endianness } from 'node:os'
import { mechanicalGroups } from './DetailPack.mjs'

const defaultPack = fileURLToPath(new URL('../Content/Pearl/Data',import.meta.url))
const clamp = x => Math.max(0, Math.min(1,x))
const gltf = ([x,y,z]) => [-x,y,-z]
const ue = ([x,y,z]) => [-x*100,-z*100,y*100]
const vec = (a,op,b) => a.map((v,k) => op(v,b[k]))
const sub = (a,b) => vec(a,(x,y)=>x-y,b)
const cross = ([a,b,c],[x,y,z]) => [b*z-c*y,c*x-a*z,a*y-b*x]
const dot = (a,b) => a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
const unit = a => {
  const n = Math.hypot(...a)
  if (!n || !Number.isFinite(n)) throw Error('Invalid normal or tangent')
  return a.map(x=>x/n)
}
const bounds = () => ({min:[Infinity,Infinity,Infinity],max:[-Infinity,-Infinity,-Infinity]})
function expand(box,p) {
  box.min=vec(box.min,Math.min,p)
  box.max=vec(box.max,Math.max,p)
}
function packAt(dir) {
  const meta=JSON.parse(readFileSync(join(dir,'Car.json'),'utf8'))
  const data=readFileSync(join(dir,'Car.bin'))
  const {vertices,indices,sections}=meta
  if(endianness()!=='LE' || !Number.isSafeInteger(vertices) || !Number.isSafeInteger(indices)
      || data.length!==vertices*24+indices*4) throw Error('Incompatible Car.bin')
  const xyz=new Float32Array(data.buffer,data.byteOffset,vertices*6)
  const faces=new Uint32Array(data.buffer,data.byteOffset+vertices*24,indices)
  let cursor=0
  sections.forEach(({start,count})=>{
    if(start!==cursor || !Number.isSafeInteger(count) || count<=0 || count%3) throw Error('Invalid part index range')
    cursor+=count
  })
  if(cursor!==indices) throw Error('Incomplete part index ranges')
  function point(i,off=0) {
    if (i>=vertices) throw Error('Invalid source index')
    const j=i*6+off, p=[xyz[j],xyz[j+1],xyz[j+2]]
    if(!p.every(Number.isFinite)) throw Error('Invalid source vertex')
    return p
  }
  return {sections,faces,point,revision:meta.revision}
}

// Preserve clockwise Unreal winding after glTF's own Y/Z swap. Negate X
// and Z before import, a proper rotation that preserves triangle order.
function readRange(pack,index) {
  const section=pack.sections[index], {start,count,finish}=section
  const ids=[], box=bounds()
  let area=0, inward=0
  for(let j=start;j<start+count;j+=3) {
    const i=pack.faces[j], k=pack.faces[j+1], l=pack.faces[j+2]
    const a=pack.point(i), b=pack.point(k), c=pack.point(l)
    const n=cross(sub(b,a),sub(c,a))
    const w=Math.hypot(...n)
    // Zero-area poles at duplicated ring seams do not form a surface.
    if(w<1e-15) continue
    if(finish==='pearl-paint') {
      area+=w
      if(dot(n,sub(a,[0,.8,0]))<0) inward+=w
    }
    ids.push(i,k,l)
    for(const p of [a,b,c]) expand(box,ue(p))
  }
  const flip=area*10000>12 && inward>.97*area
  if(flip) for(let j=0;j<ids.length;j+=3) [ids[j+1],ids[j+2]]=[ids[j+2],ids[j+1]]
  return {index,section,box,ids,flip}
}

function encodeMesh(pack,ranges,name) {
  const placed=bounds(), slots=new Map(), sourceRanges=[]
  for(const r of ranges) {
    expand(placed,r.box.min)
    expand(placed,r.box.max)
    const s=r.section
    const key=JSON.stringify([s.color,s.rough,s.metal,s.emission])
    if(!slots.has(key)) slots.set(key,[])
    slots.get(key).push(r)
  }
  const originCm=placed.min.map((x,k)=>(x+placed.max[k])*.5)
  const center=[originCm[0]/100,originCm[2]/100,originCm[1]/100]
  const doc={asset:{version:'2.0',generator:'Pearl high-detail exporter'},scene:0,
    scenes:[{nodes:[0]}],nodes:[{mesh:0,name}],meshes:[{name,primitives:[]}],
    buffers:[],bufferViews:[],accessors:[],materials:[]}
  let bytes=0, triangles=0
  const blocks=[]
  function attribute(values,size,limits={},isIndex=false) {
    const data=isIndex ? new Uint32Array(values) : new Float32Array(values)
    const bufferView=doc.bufferViews.push({buffer:0,byteOffset:bytes,byteLength:data.byteLength,
      target:isIndex?34963:34962})-1
    bytes+=data.byteLength
    blocks.push(Buffer.from(data.buffer))
    return doc.accessors.push({bufferView,componentType:isIndex?5125:5126,
      count:data.length/size,type:size===1?'SCALAR':'VEC'+size,...limits})-1
  }
  for(const parts of slots.values()) {
    const s=parts[0].section, material=doc.materials.length
    doc.materials.push({name:name+'_Finish_'+material,
      pbrMetallicRoughness:{baseColorFactor:[...s.color.map(clamp),1],
        metallicFactor:clamp(s.metal),roughnessFactor:clamp(s.rough)},
      emissiveFactor:(s.emission??[0,0,0]).map(clamp),doubleSided:true})
    const positions=[], normals=[], uvs=[], tangents=[], indices=[], box=bounds()
    for(const {section,index,box:partBox,ids,flip} of parts) {
      const firstIndex=indices.length, remap=new Map()
      // Project the entire triangle through its largest face. Deriving UVs
      // separately in each vertex's rotating tangent frame collapses cylindrical
      // surfaces to a line when Interchange rebuilds the fallback tangents.
      for(let j=0;j<ids.length;j+=3) {
        const a=gltf(pack.point(ids[j])), b=gltf(pack.point(ids[j+1])), c=gltf(pack.point(ids[j+2]))
        const face=cross(sub(b,a),sub(c,a)), mag=face.map(Math.abs)
        const k=mag.indexOf(Math.max(...mag)), u=(k+1)%3, v=(k+2)%3
        const sign=face[k]<0?-1:1
        const chart=2*k+Number(sign<0)
        for(let q=j;q<j+3;q++) {
          const i=ids[q], key=i*6+chart
          if(!remap.has(key)) {
            remap.set(key,positions.length/3)
            const p=sub(gltf(pack.point(i)),center).map(Math.fround)
            const n=unit(gltf(pack.point(i,3))).map(x=>flip?-x:x)
            const du=[0,0,0]
            du[u]=1
            du[k]=-face[u]/face[k]
            const tangent=sub(du,n.map(x=>dot(n,du)*x))
            const t=unit(Math.hypot(...tangent)>.0001 ? tangent :
              cross(Math.abs(n[1])<.9?[0,1,0]:[0,0,1],n))
            positions.push(...p)
            normals.push(...n)
            tangents.push(...t,dot(face,n)<0?-1:1)
            // One tile per 10 cm, using the same local origin as the GLB.
            uvs.push(10*p[u],sign*10*p[v])
            expand(box,p)
          }
          indices.push(remap.get(key))
        }
      }
      triangles+=ids.length/3
      sourceRanges.push({sectionIndex:index,source:section,boundsCm:partBox,
        explodeCm:ue(section.offset),primitive:material,firstIndex,indexCount:ids.length,flip})
    }
    doc.meshes[0].primitives.push({material,mode:4,indices:attribute(indices,1,{},true),
      attributes:{POSITION:attribute(positions,3,box),NORMAL:attribute(normals,3),
        TANGENT:attribute(tangents,4),TEXCOORD_0:attribute(uvs,2)}})
  }
  doc.buffers.push({byteLength:bytes})
  const json=Buffer.from(JSON.stringify(doc))
  const pad=Buffer.alloc((4-json.length%4)%4,32)
  const header=Buffer.from(new Uint32Array([0x46546c67,2,28+json.length+pad.length+bytes,
    json.length+pad.length,0x4e4f534a]).buffer)
  const bin=Buffer.from(new Uint32Array([bytes,0x004e4942]).buffer)
  return {glb:Buffer.concat([header,json,pad,bin,...blocks]),
    record:{file:name+'.glb',originCm,boundsCm:placed,triangles,materials:slots.size,
      ranges:sourceRanges.sort((a,b)=>a.sectionIndex-b.sectionIndex)}}
}

export function exportNanite({id,name,split=false,out,pack=defaultPack,mechanical=false}) {
  if(mechanical) {
    if(id || name!==undefined || split)throw Error('Use --mechanical alone for one static mesh per group')
    id='mechanical'
  }
  if(!id || !out || !/^[a-zA-Z0-9_]+$/.test(id)) throw Error('Specify --id <component> --out <new folder>')
  const source=packAt(pack)
  const selected=[], skipped=[]
  source.sections.forEach((s,i)=>{
    if(mechanical ? !mechanicalGroups.has(s.id) : s.id!==id || (name!==undefined && s.name!==name)) return
    if(s.opacity<1 || /glass|lens-cover|moonroof/.test(s.finish??'')) {
      skipped.push({index:i,name:s.name,reason:'translucent'})
      return
    }
    const part=readRange(source,i)
    if(part.ids.length) selected.push(part)
    else skipped.push({index:i,name:s.name,reason:'no area'})
  })
  if(!selected.length) throw Error('No opaque triangle ranges matched '+id+' '+(name??''))
  const dest=resolve(out)
  const folder=basename(dest)
  if(!/^[A-Za-z0-9_]{1,60}$/.test(folder)) throw Error('Use an alphanumeric output folder with optional underscores')
  const manifest={version:1,revision:source.revision,id,split,folder,skipped,meshes:[]}
  mkdirSync(dest)
  const batches=mechanical ? Map.groupBy(selected,r=>r.section.id).values() :
    split ? selected.map(r=>[r]) : [selected]
  for(const batch of batches) {
    const group=batch[0].section.id
    if(!/^[a-zA-Z0-9_]+$/.test(group))throw Error('Invalid group name')
    const stem='SM_Pearl_'+group+(split||name?'_'+batch[0].index:'')
    const {glb,record}=encodeMesh(source,batch,stem)
    record.group=group
    writeFileSync(join(dest,record.file),glb,{flag:'wx'})
    manifest.meshes.push(record)
  }
  writeFileSync(join(dest,'assembly.json'),JSON.stringify(manifest)+'\n',{flag:'wx'})
  return manifest
}

if(process.argv[1] && resolve(process.argv[1])===fileURLToPath(import.meta.url)) {
  const {values}=parseArgs({options:{id:{type:'string'},name:{type:'string'},out:{type:'string'},
    split:{type:'boolean'},mechanical:{type:'boolean'},pack:{type:'string'}}})
  const result=exportNanite(values)
  console.log(result.meshes.length,'meshes,',result.meshes.reduce((n,m)=>n+m.triangles,0),
    'triangles,',result.skipped.length,'skipped ranges,',resolve(values.out,'assembly.json'))
}
