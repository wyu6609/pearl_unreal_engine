// Japan-built US 2022 RAV4 Hybrid, December 2021 changeover, non-vacuum ECB.
// See Docs/XA50.md for Toyota part groups, the two control units and limits.
// The gallery uses source mm (+X aft, +Y up, +Z driver side). Solids and
// separation offsets are converted together so the exporter sees only metres.
export function addBrakeDetails(T, parent) {
  const group = new T.Group()
  group.name = 'brakeControl'
  parent.add(group)
  const finish = (color, metalness, roughness) => new T.MeshStandardMaterial({ color, metalness, roughness })
  const alloy = finish(0xb4c0c7, .74, .4), zinc = finish(0x83939c, .68, .37)
  const carbon = finish(0x323b43, .27, .39), steel = finish(0x65727b, .79, .33)
  const rubber = finish(0x182127, .02, .68), brass = finish(0xc8a05d, .72, .34)
  const copper = finish(0xd07738, .75, .32), board = finish(0x12634e, .12, .37)
  const nylon = finish(0xe5e3cf, .03, .41), fluid = finish(0xdcb76e, .17, .3)
  const teal = finish(0x267f92, .29, .44), marking = finish(0xe6bb3d, .21, .4)
  const V = p => new T.Vector3(...p)
  const add = (name, mat, geometry, move) => {
    const mesh = new T.Mesh(geometry.scale(.001, .001, .001), mat)
    mesh.name = name
    mesh.userData.offset = move.map(n => n * .001)
    group.add(mesh)
  }
  // Stamped plates and cast covers use clipped corners. Leave very small
  // contacts square so the board remains inexpensive to render.
  function block(name, mat, p, size, move, corner = 0) {
    const [w, h, d] = size
    let geo
    if (corner) {
      const x = w / 2, y = h / 2, c = Math.min(x*.8, y*.8, corner)
      const profile = new T.Shape()
      profile.moveTo(-x+c,-y)
      for (const q of [[x-c,-y],[x,-y+c],[x,y-c],[x-c,y],[-x+c,y],[-x,y-c],[-x,-y+c]]) profile.lineTo(...q)
      profile.closePath()
      geo = new T.ExtrudeGeometry(profile, { depth:d, bevelEnabled:false }).translate(0,0,-d/2)
    } else geo = new T.BoxGeometry(...size)
    add(name, mat, geo.translate(...p), move)
  }
  function rod(name, mat, a, b, r, move, n = 16, end = r) {
    const axis = V(b).sub(V(a))
    const g = new T.CylinderGeometry(end, r, axis.length(), n)
    g.applyQuaternion(new T.Quaternion().setFromUnitVectors(V([0,1,0]), axis.normalize()))
    add(name, mat, g.translate(...V(a).lerp(V(b),.5).toArray()), move)
  }
  const ax = (name, mat, a, b, y, z, r, move, n=20, tip=r) =>
    rod(name,mat,[a,y,z],[b,y,z],r,move,n,tip)
  function line(name, mat, points, r, move) {
    const path = new T.CatmullRomCurve3(points.map(V))
    add(name,mat,new T.TubeGeometry(path, points.length*4, r, 8, false),move)
  }
  function spring(name, a, b, y, z, r, turns, move) {
    const pts = Array.from({length:turns*10+1}, (_,i) => {
      const t = i / (turns*10), theta = t * turns * 2 * Math.PI
      return V([a+t*(b-a),y+r*Math.cos(theta),z+r*Math.sin(theta)])
    })
    add(name,steel,new T.TubeGeometry(new T.CatmullRomCurve3(pts),pts.length,1.15,6,false),move)
  }
  const shift = (d,x,y,z) => [d[0]+x,d[1]+y,d[2]+z]
  const pedal = [255,105,444], cylinder = [-112,71,551], hydraulic = [-73,46,383]
  const pump = [-255,-50,261], abs = [-97,76,-470]
  const wiring = [25,247,72], pipes = [-30,-314,0]
  const x = -812, y = 770, z = 423
  // The garage creates its pedal only when a driver is loaded. Reuse the
  // garage pivot and foot pad position for the independent inspection mesh.
  for (const s of [-1,1]) {
    const o = shift(pedal,-65,44,s*41)
    block('Pedal support cheek',zinc,[-884,749,z+s*33],[179,76,6],o,15)
    rod('Pedal pivot bushing',carbon,[x,y,z+s*24],[x,y,z+s*39],13,o)
    rod('Pedal retainer',steel,[x,y,z+s*39],[x,y,z+s*45],11,o,6)
  }
  rod('Brake pedal pivot',steel,[x,y,376],[x,y,470],7,pedal)
  rod('Brake pedal arm',carbon,[x,y,411],[x,y,435],17,pedal)
  block('Brake pedal arm',steel,[-797,694,423],[18,155,20],pedal,3)
  rod('Brake pedal arm',steel,[x,y,z],[-797,730,z],10,pedal)
  rod('Brake pedal arm',steel,[-797,620,z],[-708,594,z],12,pedal,8)
  block('Brake pedal pad',rubber,[-707,594,z],[24,79,126],pedal,5)
  block('Brake pedal pad',zinc,[-696,594,z],[4,72,119],pedal)
  for(let i=-2;i<=2;i++) block('Brake pedal ribs',carbon,[-692,594+13*i,z],[6,9,111],pedal,1)
  rod('Brake pedal pin',brass,[-797,698,402],[-797,698,444],6,pedal)
  const sensor = shift(pedal,0,0,99)
  rod('Pedal stroke sensor',carbon,[x,y,468],[x,y,484],24,sensor,24)
  block('Stroke sensor connector',teal,[-834,762,476],[26,18,19],sensor,3)
  block('Stop lamp switch',carbon,[-765,738,z],[28,20,23],sensor,3)
  ax('Stop lamp plunger',nylon,-791,-776,738,z,4,sensor)
  block('Stop lamp switch stay',zinc,[-771,745,443],[6,35,50],sensor,2)
  const push = shift(cylinder,113,0,10)
  for (const s of [-1,1]) block('Brake pushrod',zinc,[-812,698,z+s*14],[43,18,5],push,5)
  ax('Brake pushrod',steel,-985,-827,698,z,7,push)
  ax('Brake pushrod',steel,-840,-829,698,z,17,push,12)
  for(let i=0;i<5;i++) ax('Pushrod bellows',rubber,-975+i*8,-970+i*8,698,z,22-i*1.5,cylinder)
  // One tandem unit, two independent pressure outlets and a stroke simulator.
  // Covers can be removed without hiding the visible piston train.
  const caseShift = shift(cylinder,0,-79,32)
  block('Brake shell booster flange',alloy,[-980,698,z],[13,98,103],caseShift,10)
  ax('Brake shell master cylinder',alloy,-1170,-982,698,z,30,caseShift,28)
  for(const a of [-1175,-1150,-1092,-1027,-998]) ax('Brake shell cylinder rib',zinc,a,a+8,698,z,34,caseShift)
  for(const a of [-1,1]) for(const b of [-1,1]) {
    ax('Booster stud',steel,-996,-960,698+a*35,z+b*38,4,cylinder)
    ax('Booster flange nut',zinc,-973,-965,698+a*35,z+b*38,8,cylinder,6)
  }
  for (const [i,c] of [-1005,-1084].entries()) {
    const o = shift(cylinder,-i*48,0,0)
    ax('Master piston '+(i+1),alloy,c-23,c+23,698,z,14,o)
    for(const b of [-21,12]) {
      ax('Master piston seal',rubber,c+b,c+b+5,698,z,17,o)
      ax('Master piston '+(i+1),brass,c+b+5,c+b+8,698,z,16,o)
    }
    spring('Master return spring',c-55,c-23,698,z,11,6,o)
  }
  ax('Cylinder end plug',zinc,-1179,-1166,698,z,22,cylinder,8)
  ax('Brake shell stroke simulator',zinc,-1166,-1026,709,480,23,caseShift)
  ax('Stroke simulator piston',brass,-1074,-1026,709,480,14,hydraulic)
  spring('Stroke simulator spring',-1153,-1074,709,480,13,10,hydraulic)
  ax('Simulator end plug',steel,-1168,-1153,709,480,19,hydraulic,6)
  block('Brake shell booster manifold',alloy,[-1100,751,437],[140,49,91],caseShift,7)
  const bottle = shift(cylinder,-33,134,-6)
  for(const a of [-1139,-1063]) {
    rod('Reservoir seal',rubber,[a,771,z],[a,785,z],14,cylinder)
    rod('Reservoir spigot',nylon,[a,776,z],[a,795,z],9,bottle)
  }
  block('Brake fluid reservoir',nylon,[-1100,812,z],[127,55,76],bottle,12)
  block('Reservoir molding seam',zinc,[-1100,817,z],[131,3,80],bottle)
  block('Reservoir sight strip',fluid,[-1096,803,462],[66,14,3],bottle)
  rod('Reservoir filler neck',nylon,[-1130,835,z],[-1130,857,z],23,bottle)
  const cap = shift(bottle,0,68,0)
  rod('Brake fluid cap',carbon,[-1130,851,z],[-1130,867,z],28,cap,26)
  for (let i=0;i<16;i++) {
    const a = Math.PI*i/8
    rod('Cap knurl',rubber,[-1130+28*Math.sin(a),853,z+28*Math.cos(a)],
      [-1130+28*Math.sin(a),864,z+28*Math.cos(a)],2,cap,6)
  }
  block('Fluid cap marking',marking,[-1130,867,z],[25,1,5],cap)
  block('Reservoir level switch',carbon,[-1038,810,424],[22,18,29],bottle,4)
  // Pump rotor axis follows source X. The stationary flux case and caps
  // separate from the shaft and armature during the exploded view.
  function motor(label,a,b,y,z,r,travel) {
    const shell = shift(travel,0,-90,0)
    ax('Brake shell '+label+' motor',zinc,a,b,y,z,r,shell,28)
    for (const c of [a,b-4]) ax('Brake shell '+label+' cap',carbon,c,c+4,y,z,r+1,shell)
    ax(label+' armature',steel,a-5,b+9,y,z,5,travel)
    ax(label+' armature',alloy,a+10,b-10,y,z,r*.56,travel)
    for(let i=0;i<8;i++) {
      const theta = i*Math.PI/4
      ax(label+' winding',copper,a+7,b-7,y+Math.cos(theta)*r*.58,z+Math.sin(theta)*r*.58,r*.19,travel,8)
    }
    ax(label+' commutator',brass,a+2,a+9,y,z,10,travel)
    ax(label+' eccentric',steel,b,b+10,y+2,z,10,travel)
  }
  motor('Booster pump',-1164,-1084,727,266,31,pump)
  block('Booster pump head',alloy,[-1059,735,266],[50,76,85],pump,7)
  block('Accumulator support',steel,[-1054,694,226],[52,9,169],pump,3)
  const acc = shift(pump,-65,17,-95)
  ax('Brake shell pressure accumulator',carbon,-1158,-1053,737,190,38,acc,30)
  ax('Brake shell accumulator dome',carbon,-1174,-1158,737,190,22,acc,30,38)
  ax('Accumulator diaphragm',rubber,-1117,-1110,737,190,34,acc)
  ax('Accumulator neck',zinc,-1055,-1030,737,190,18,acc,8)
  ax('Accumulator end cap',zinc,-1179,-1170,737,190,16,acc,8)
  line('Accumulator pressure line',zinc,[[-1032,737,190],[-1016,737,190],[-1016,738,265],[-1037,738,265]],5,pump)
  line('Booster pressure line',zinc,[[-1058,758,300],[-1058,765,342],[-1080,762,395]],5,hydraulic)
  line('Reservoir pump feed',rubber,[[-1126,805,390],[-1125,798,332],[-1064,792,279],[-1055,767,273]],8,hydraulic)
  for(const [i,label] of ['Accumulator pressure sensor','Reaction force sensor','Servo pressure sensor'].entries()) {
    const a = -1150+i*42
    rod(label,brass,[a,741,407],[a,741,382],10,hydraulic,6)
    rod('Pressure transducer socket',carbon,[a,741,384],[a,741,370],8,hydraulic)
  }
  for(const [i,name] of ['Linear pressure control valve','Linear pressure release valve'].entries()) {
    const a = -1139+i*60
    rod(name,steel,[a,721,437],[a,765,437],9,hydraulic)
    rod('Linear valve coil',copper,[a,739,437],[a,756,437],14,hydraulic)
  }
  // ECU 1 is on the booster. ECU 2 is on the separately bracketed hydraulic
  // actuator. Small board shapes are visual stand-ins, not controller layouts.
  function ecu(number,a,y,z,travel,direction) {
    const o = shift(travel,0,55,0), lid = shift(o,direction*98,0,0)
    block('Skid control ECU '+number,board,[a,y,z],[4,65,91],o,2)
    block('Brake shell ECU '+number+' cover',carbon,[a+direction*13,y,z],[23,72,96],lid,6)
    block('ECU processor',carbon,[a+direction*4,y+9,z-11],[5,23,26],o)
    for(let i=0;i<8;i++) {
      block('ECU pin bank',brass,[a+direction*3,y-10,z-30+i*8],[2,7,2],o)
      block('ECU driver',zinc,[a+direction*3,y+24,z-32+i*9],[3,5,6],o)
    }
    for(const h of [-27,27])for(const j of [-37,37])
      ax('ECU cover bolt',steel,a+direction*17,a+direction*29,y+h,z+j,3,lid,6)
    block('Skid ECU connector',carbon,[a,y,z+48],[32,38,21],o,3)
    block('Plug safety lock',teal,[a,y-2,z+59],[25,28,8],o,3)
  }
  ecu(1,-1173,749,436,hydraulic,-1)
  // Actuator in the opposite cowl bay. Two inputs and four wheel outlets.
  motor('ABS pump',-1190,-1125,735,-308,34,abs)
  block('Brake shell ABS hydraulic block',alloy,[-1087,735,-308],[76,98,126],shift(abs,0,-103,0),9)
  ecu(2,-1044,735,-308,abs,1)
  block('ABS mounting tray',steel,[-1103,675,-308],[181,7,153],shift(abs,0,-168,0),2)
  for (const [a,c] of [[-1150,-308],[-1057,-357],[-1057,-259]]) {
    rod('ABS mount isolator',rubber,[a,664,c],[a,688,c],14,abs)
    rod('ABS mount bolt',zinc,[a,655,c],[a,689,c],5,abs,6)
  }
  for (let k=0;k<4;k++) for(const [row,name] of ['ABS inlet valve','ABS outlet valve'].entries()) {
    const h = 719+row*33, c = -349+k*27.5
    const o = shift(abs,0,row*46-21,(k-1.5)*22)
    ax(name,steel,-1108,-1056,h,c,6,o)
    ax('ABS solenoid winding',copper,-1097,-1072,h,c,10,o)
    ax('ABS valve collar',zinc,-1073,-1068,h,c,11,o)
    ax('ABS valve plunger',brass,-1066,-1048,h,c,4,o)
  }
  function port(a,c,move) {
    rod('Flare nut',brass,[a,779,c],[a,792,c],7,move,6)
    rod('Line collar',steel,[a,791,c],[a,799,c],4.5,move)
  }
  for (let k=0;k<2;k++) {
    const a = -1080-k*42, c = -329+k*45, t = -1068-k*38
    port(-1069,c,abs)
    rod('Master chamber outlet',brass,[a,750,400],[a,750,382],7,hydraulic,6)
    line('Master circuit '+(k+1),zinc,[[a,750,384],[a,750,356],[t,815,325],
      [t,818,120],[t,818,-127],[t,824,c+32],[-1069,818,c],[-1069,791,c]],2.7,shift(pipes,0,275,0))
  }
  line('Pedal stroke harness',teal,[[-835,762,476],[-901,747,486],[-944,778,521],[-1082,772,515],[-1173,749,495]],4,wiring)
  line('Stop lamp switch lead',carbon,[[-752,738,423],[-758,763,476],[-834,762,476]],3,wiring)
  line('Brake level switch lead',carbon,[[-1032,810,424],[-1036,835,460],[-1115,841,497],[-1173,749,495]],3,wiring)
  line('Skid ECU harness',carbon,[[-1173,749,495],[-1193,800,486],[-1154,863,355],[-1155,860,0],
    [-1154,849,-202],[-1054,820,-219],[-1044,735,-249]],6,wiring)
  line('Booster pump lead',carbon,[[-1160,747,266],[-1170,767,271],[-1154,820,287],[-1154,863,355]],4,wiring)
  // Flexible sections end on the existing front-leading and rear-trailing
  // caliper castings. Their end hardware follows the stock caliper offset.
  for(const s of [-1,1]) for (const front of [true,false]) {
    const side = s>0?'LH':'RH', label = (front?'Front ':'Rear ')+side
    const a = front?-1345:1345, c = s*(front?662:635)
    const outZ = (front?-335:-281)+s*13.5
    const start = [[-1108,791,outZ],[-1108,811,outZ],[-1131,837+9*s,outZ]]
    port(-1108,outZ,abs)
    const mount = [front?-1344:1134,front?545:389,c]
    const move = shift(pipes,front?-53:84,front?-48:0,s*118)
    const path = front ? [
      ...start,[-1154,848,s*204],[-1172,842,s*464],[-1174,761,s*502],
      [-1172,671,s*531],[-1220,581,s*564],[-1292,549,s*603],mount
    ] : [
      ...start,[-1082,849,s*201],[-1063,866,s*465],[-1048,677,s*516],[-1001,439,s*545],
      [-887,306,s*568],[-720,267,s*579],[-218,267,s*579],[286,267,s*579],
      [765,267,s*579],[916,301,s*585],[1011,374,s*600],mount
    ]
    // Keep the short RH line on the passenger side of the actuator.
    if (s<0) {
      if (front) path[3]=[-1154,840,-407]
      else path[3]=[-1082,847,-366]
    }
    line(label+' brake tube',zinc,path,2.75,move)
    for(const j of (front?[4,6]:[4,7,8,9,10])) {
      block('Brake tube clip',carbon,path[j],[13,11,14],move,2)
      block('Brake clip retainer',zinc,shift(path[j],0,6,0),[17,3,20],move)
    }
    const hoseMove = [front?-165:155,-443,s*518]
    block('Flex hose stay',steel,mount,[29,8,42],move,3)
    rod('Brake hose union',zinc,shift(mount,0,10,0),shift(mount,0,-17,0),7,move,6)
    const banjo = [front?-1470:1458,front?383:385,(front?731:736)*s]
    const flexible = front?
      [mount,[-1353,511,s*662],[-1401,452,s*635],[-1472,431,s*653],[-1470,388,s*691],banjo]:
      [mount,[1164,357,s*642],[1254,414,s*624],[1379,461,s*635],[1459,429,s*680],banjo]
    line(label+' flex hose',rubber,flexible,5.25,hoseMove)
    rod('Hose ferrule',zinc,mount,shift(mount,0,-26,0),7,hoseMove)
    const castTravel = [front?-190:190,-532,s*960]
    rod('Caliper banjo',brass,shift(banjo,0,0,-12*s),shift(banjo,0,0,9*s),8,castTravel,12)
    rod('Banjo bolt',steel,shift(banjo,0,0,-17*s),shift(banjo,0,0,-10*s),7,castTravel,6)
    const sensorPath = path.slice(3).map(([u,v,w])=>[u+14,v+9,w-s*8])
    const pickup = [a,407,742*s]
    const wire = shift(move,27,39,-s*58)
    line(label+' wheel speed lead',carbon,[[-1044,735,-249],[-1023,796,-246],...sensorPath,
      [front?-1314:1265,front?493:436,s*680],pickup],3.3,wire)
    rod(label+' speed pickup',teal,pickup,shift(pickup,0,0,21*s),7,wire)
    block('Sensor connector',carbon,shift(mount,14,9,-s*8),[24,16,18],wire,3)
    if(!front) {
      const target = [1458,s===1?401:323,710*s]
      line(label+' parking actuator lead',carbon,[sensorPath.at(-1),[1191,444,s*642],
        [1390,488,s*651],[1468,455,s*666],target],4,wire)
      block('Parking actuator connector',teal,target,[21,13,14],[190,-532,800*s],3)
    }
  }
}
