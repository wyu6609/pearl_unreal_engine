// Final offline pass shared by the Pearl exporter and pack regression tools.
// The source is metres, Three Y-up. Profile routines deliberately use mm.
import {readFileSync,writeFileSync,mkdirSync} from 'node:fs'
import {resolve,dirname} from 'node:path'
import {fileURLToPath} from 'node:url'
import {endianness} from 'node:os'
import assert from 'node:assert/strict'
import {edgeProfile} from './EdgeProfiles.mjs'
import {extrudedRim} from './ExtrudedRims.mjs'
import {jointDetails} from './JointDetails.mjs'
import {fastenerProfile} from './FastenerProfiles.mjs'

const root=resolve(dirname(fileURLToPath(import.meta.url)),'../Content/Pearl/Data')
export const mechanicalGroups=new Set(('engine engineHardware engineWiring transaxle powerSplit MG1 MG2 rear brakes suspension steering '+
  'cooling manifold strut rearShock rearSpring rearFrame rearLinks rearAxle cables inverter chassis accelerator brakeControl '+
  'fuel battery hybridControl wiring bay floor exhaust distribution underCover washers spareJack hitch spareScrew '+
  'spareHolder roofWiring frontRadar leftRadar rightRadar backupCamera forwardCamera wheels spareWheel').split(' '))

function catalog() {
  const ids=new Map()
  for(const file of ['Body','Drive','Systems']){
    for(const line of readFileSync(resolve(root,'Parts-'+file+'.tsv'),'utf8').replace(/^\uFEFF/,'').split(/\r?\n/)){
      if(!line) continue
      const [id,name]=line.split('\t')
      ids.set(id+':'+name,ids.size+1)
    }
  }
  return ids
}

function unpack(section,xyz,faces,ids) {
  const remap=new Map(),positions=[],normals=[],indices=[]
  for(let j=section.start;j<section.start+section.count;j++){
    const k=6*faces[j]
    if(!remap.has(k)){
      remap.set(k,remap.size)
      positions.push(xyz[k]*1000,xyz[k+1]*1000,xyz[k+2]*1000)
      normals.push(xyz[k+3],xyz[k+4],xyz[k+5])
    }
    indices.push(remap.get(k))
  }
  const catalogId=ids.get(section.id+':'+section.name)
  assert(catalogId,'Catalog entry missing for '+section.name)
  return {...section,positions,normals,indices,catalogId}
}

export function writeDetailPack(out,manifest,xyz,faces) {
  assert.equal(endianness(),'LE')
  assert(!manifest.detail,'Start from the donor. Do not bevel an already detailed pack.')
  assert.equal(xyz.length,manifest.vertices*6)
  assert.equal(faces.length,manifest.indices)
  const ids=catalog(),sections=[],features={}
  const detail={version:1,sourceTriangles:faces.length/3,sectionsRefined:0,features}
  // Fixed scratch budget, one stream per type. Never merge across section
  // boundaries. Picking, exploded offsets and animation need private vertices.
  const verts=new Float32Array(6*4000000),tris=new Uint32Array(3*5000000)
  let nv=0,ni=0
  for(const s of manifest.sections){
    const part=unpack(s,xyz,faces,ids)
    const candidate=mechanicalGroups.has(s.id) && s.opacity>=.99 && !s.emission && s.name!=='Runner weld'
    const profile=fastenerProfile(part) ?? (candidate ? edgeProfile(part) ?? extrudedRim(part) : null)
    const extras=jointDetails(profile?{...part,...profile}:part)
    if(profile||extras)detail.sectionsRefined++
    const start=ni
    function emit(mesh){
      const {positions:p,normals:n,indices:f}=mesh
      assert.equal(n.length,p.length)
      assert(f.length%3===0 && f.length>0 && ni+f.length<=tris.length)
      const weld=new Map(),local=new Uint32Array(p.length/3)
      for(let i=0;i<p.length;i+=3) {
        const v=[p[i]/1000,p[i+1]/1000,p[i+2]/1000,n[i],n[i+1],n[i+2]].map(Math.fround)
        assert(v.every(Number.isFinite))
        const key=v.join('/')
        if(!weld.has(key)){
          verts.set(v,6*nv)
          weld.set(key,nv++)
        }
        local[i/3]=weld.get(key)
      }
      for(const index of f){
        assert(Number.isInteger(index)&&index>=0&&index<local.length)
        tris[ni++]=local[index]
      }
      for(const [key,count] of Object.entries(mesh.features??{}))features[key]=(features[key]??0)+count
    }
    if(!extras?.replace)emit(profile??part)
    if(extras)emit(extras)
    const section={...s,start,count:ni-start}
    if(profile?.turningAxis) section.turningAxis=profile.turningAxis
    sections.push(section)
  }
  const metadata={...manifest,detail,vertices:nv,indices:ni,sections}
  const binary=Buffer.concat([Buffer.from(verts.buffer,0,24*nv),Buffer.from(tris.buffer,0,4*ni)])
  assert(binary.length<100*1024*1024,'Pack exceeds repository budget')
  mkdirSync(out,{recursive:true})
  writeFileSync(resolve(out,'Car.bin'),binary)
  writeFileSync(resolve(out,'Car.json'),JSON.stringify(metadata)+'\n')
  console.log({vertices:nv,triangles:ni/3,bytes:binary.length,...detail})
  return metadata
}

if(process.argv[1] && resolve(process.argv[1])===fileURLToPath(import.meta.url)){
  const [, ,src,out]=process.argv
  assert(src&&out&&resolve(src)!==resolve(out),'node Tools/DetailPack.mjs donorDirectory outputDirectory')
  const manifest=JSON.parse(readFileSync(resolve(src,'Car.json')))
  const b=readFileSync(resolve(src,'Car.bin'))
  assert.equal(b.length,24*manifest.vertices+4*manifest.indices)
  writeDetailPack(out,manifest,new Float32Array(b.buffer,b.byteOffset,manifest.vertices*6),
    new Uint32Array(b.buffer,b.byteOffset+24*manifest.vertices,manifest.indices))
}
