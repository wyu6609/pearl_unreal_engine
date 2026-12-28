// Standalone geometry in the existing world-space, millimetre Pearl frame.
// These are visual manufacturing details. P-#### identifies a Pearl catalog
// record, never an OEM marking. Cross sections and die sizes are estimates.
const tau = 2 * Math.PI
const add = (a,b) => a.map((v,i) => v+b[i])
const sub = (a,b) => a.map((v,i) => v-b[i])
const scale = (v,k) => v.map(x => x*k)
const dot = (a,b) => a[0]*b[0]+a[1]*b[1]+a[2]*b[2]
const cross = ([a,b,c],[x,y,z]) => [b*z-c*y,c*x-a*z,a*y-b*x]
const unit = v => scale(v,1/Math.hypot(...v))

function bounds(p) {
  const lo = [Infinity,Infinity,Infinity], hi = lo.map(x=>-x)
  for (let i=0; i<p.length; ++i) {
    lo[i%3] = Math.min(lo[i%3],p[i])
    hi[i%3] = Math.max(hi[i%3],p[i])
  }
  return {lo,hi,center:scale(add(lo,hi),.5),size:sub(hi,lo)}
}

// A closed annular cross-section. Sweep in the same direction as the weld
// travel. Ripple phase bends across the bead and the toes remain seated.
function seam(mesh,origin,axis,rings,steps,profile) {
  const a = unit(axis), u = unit(cross(a,[0,0,1])), v = cross(a,u)
  const k = profile.length
  for (let i=0;i<steps;i++) {
    const t = tau*i/steps, radial = add(scale(u,Math.cos(t)),scale(v,Math.sin(t)))
    const ripple = rings*t+.46*Math.sin(3*t)+.23*Math.cos(11*t)
    for (let j=0;j<k;j++) {
      const [radius,h,weight=0] = profile[j]
      const phase = ripple+1.6*(1-weight)
      const crest = .5+.37*Math.sin(phase)+.13*Math.cos(2*phase)
      const r = radius-.24*weight*crest
      mesh.positions.push(...add(origin,add(scale(radial,r),scale(a,h))))
      const next = (i+1)%steps*k, b = (j+1)%k
      mesh.indices.push(i*k+j,next+j,next+b,i*k+j,next+b,i*k+b)
    }
  }
  mesh.features.weldBeads = 1
}

// Coordinates for unoccupied strips of the casings between ribs and ports.
// axis, axial position, polar angle (degrees), character height, radius.
// Axis 2 measures from +X towards +Y. Axis 0 measures from +Y towards +Z.
const dies = new Map([
  ['MG1/MG1 case', [2,294,132,7,102]],
  ['MG2/MG2 case', [2,294,48,8,119]],
  ['rear/Motor barrel', [2,-90,135,8,122]],
  ['steering/Steering rack', [2,60,90,4.5,25]],
  ['steering/Electric steering assist', [2,-204,-40,6,51]],
  ['brakeControl/Brake shell master cylinder', [0,-1117,140,5,30]],
  ['brakeControl/Brake shell ABS pump motor', [0,-1156,-49,6,34]],
  ['brakeControl/Brake shell Booster pump motor', [0,-1124,53,6,31]],
  ['engine/Oil filter', [0,-1773,-51,6,37]],
  ['exhaust/Catalyst housing', [0,-847,136,8,64]],
  ['exhaust/Centre resonator', [0,-140,131,8,49]],
  ['cooling/Water pump cover volute', [2,-249,142,5,46]]
])

// Project each stroke onto the actual faceted surface. This works before
// and after tessellation and avoids floating marks on a polygonal shell.
function projector(part,center,U,V,N,h) {
  const points = [], faces = []
  for(let i=0;i<part.positions.length;i+=3) {
    const p = sub(part.positions.slice(i,i+3),center)
    points.push([dot(p,U),dot(p,V),dot(p,N)])
  }
  for(let i=0;i<part.indices.length;i+=3) {
    const p = points[part.indices[i]], q = points[part.indices[i+1]], r = points[part.indices[i+2]]
    if (Math.min(p[0],q[0],r[0])>3*h || Math.max(p[0],q[0],r[0])< -3*h ||
        Math.min(p[1],q[1],r[1])>h || Math.max(p[1],q[1],r[1])< -h) continue
    const a = sub(q,p), b = sub(r,p)
    const det = a[0]*b[1]-a[1]*b[0]
    if (Math.abs(det)>1e-8) faces.push({p,a,b,det})
  }
  return (x,y,depth) => {
    let z = -Infinity
    for (const {p,a,b,det} of faces) {
      const u = ((x-p[0])*b[1]-(y-p[1])*b[0])/det
      const v = ((y-p[1])*a[0]-(x-p[0])*a[1])/det
      if(u>=-1e-6 && v>=-1e-6 && u+v<=1.000001) z=Math.max(z,p[2]+a[2]*u+b[2]*v)
    }
    if (!Number.isFinite(z) || Math.abs(z)>3.5) return null
    return add(center,add(scale(U,x),add(scale(V,y),scale(N,z+depth))))
  }
}

// Seven strokes, clock-wise from the top plus the waist. The truncated
// stroke ends and drafted shoulders catch the key light in close-ups.
const strokes = [[0,3,0],[2,1.5,1],[2,-1.5,1],[0,-3,0],[-2,-1.5,1],[-2,1.5,1],[0,0,0]]
const glyph = {P:'01456','-':'6',0:'012345',1:'12',2:'01346',3:'01236',4:'1256',
  5:'02356',6:'023456',7:'012',8:'0123456',9:'012356'}
function emboss(mesh,part,box,[axis,along,angle,height,radius]) {
  const id = part.catalogId
  if (!Number.isInteger(id) || id<1 || id>9999) return false
  const a = angle*tau/360
  const n = axis===2 ? [Math.cos(a),Math.sin(a),0] : [0,Math.cos(a),Math.sin(a)]
  const u = axis===2 ? [-Math.sin(a),Math.cos(a),0] : [Math.sign(n[2]),0,0]
  const v = cross(n,u)
  const center = add(box.center,scale(n,radius))
  center[axis] = along
  const project = projector(part,center,u,v,n,height)
  const text = 'P-'+String(id).padStart(4,'0')
  const k = height/7
  for (const [i,ch] of [...text].entries()) {
    for (const segment of glyph[ch]) {
      const [cx,cy,vertical] = strokes[segment]
      const halfLength = vertical ? 1.38 : 1.84
      const base = mesh.positions.length/3
      for (const [inset,w,d] of [[0,.49,-.16],[.09,.42,.14],[.23,.26,.32]]) {
        const l = halfLength-inset, end = l-w*.94
        const loop = [[-l,0],[-end,-w],[end,-w],[l,0],[end,w],[-end,w]]
        for (const [x,y] of loop) {
          const p = project((cx+6*(i-2.5)+(vertical?-y:x))*k,(cy+(vertical?x:y))*k,d)
          if(!p || p.some((x,j)=>x<box.lo[j] || x>box.hi[j])) return false
          mesh.positions.push(...p)
        }
      }
      for(let j=0;j<6;j++) {
        for(const ring of [0,6]) {
          const a = base+ring+j, b = base+ring+(j+1)%6
          mesh.indices.push(a,b,b+6,a,b+6,a+6)
        }
      }
      for(let j=1;j<5;j++) mesh.indices.push(base,base+j+1,base+j,base+12,base+12+j,base+13+j)
    }
  }
  mesh.features.catalogMarks = 1
  return true
}

function smooth(mesh) {
  const p=mesh.positions, faces=mesh.indices, normal=new Array(p.length).fill(0)
  for(let i=0;i<faces.length;i+=3) {
    // Weight by interior angle so the stroke cap's triangle fan doesn't
    // skew its shoulder normals toward the face with more triangles.
    const offsets = faces.slice(i,i+3).map(j=>3*j)
    const points = offsets.map(j=>p.slice(j,j+3))
    for (let k=0;k<3;k++) {
      const a=sub(points[(k+1)%3],points[k]), b=sub(points[(k+2)%3],points[k])
      const n=cross(a,b), size=Math.hypot(...n), w=Math.atan2(size,dot(a,b))/size
      for(let d=0;d<3;d++) normal[offsets[k]+d]+=n[d]*w
    }
  }
  for(let i=0;i<normal.length;i+=3) mesh.normals.push(...unit(normal.slice(i,i+3)))
  return mesh
}

export function jointDetails(part) {
  const key = part.id+'/'+part.name
  const stamp = dies.get(key)
  if (!stamp && key!=='manifold/Runner weld' && key!=='strut/Front spring perch') return null
  const mesh = {positions:[],normals:[],indices:[],features:{}}
  const box = bounds(part.positions)
  if (stamp) {
    if(!emboss(mesh,part,box,stamp)) return null
  } else if(key==='manifold/Runner weld') {
    // Replace the original solid sleeve at each 39 mm tube with a hollow
    // bead. The 38.0 mm root engages the tube. Retain the 44 mm envelope.
    if(box.size.some((x,i)=>Math.abs(x-[5,44,44][i])>.05)) return null
    mesh.replace=true
    const r=Math.min(box.size[1],box.size[2])/2, h=box.size[0]/2
    seam(mesh,box.center,[1,0,0],40,240,[
      [19,-h],[r-.5,-h],[r,-1.4],[r,-1,.35],[r,-.5,.9],[r-.06,.3,1],
      [r-.47,1.15,.82],[r-1.15,1.85,.48],[19.45,h],[19,h]])
  } else {
    // Suspension.mjs locates the sloping upper edge of the lower spring
    // seat at (radius 28, height 202), rising 12 over a 31 mm run.
    const side = Math.sign(box.center[2])
    if(box.center.some((x,i)=>Math.abs(x-[-1323,624.74,side*596][i])>1) ||
       box.size.some((x,i)=>x<[70,35,70][i])) return null
    seam(mesh,[-1345,424,side*639],[47,420,-91*side],52,312,[
      [27.6,201.5],[32.8,203.6],[32.4,203.84],[31.6,204.15,.3],[30.6,204.51,.84],
      [29.8,204.95,1],[29.12,205.52,.86],[28.6,206.24,.37],[28,207],[27.6,206.8]])
  }
  return smooth(mesh)
}
