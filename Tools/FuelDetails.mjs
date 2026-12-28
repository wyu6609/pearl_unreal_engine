// A25A-FXS D-4S. Pearl vehicle coordinates in mm. The port bank and tank line
// are already in EngineDetails and the imported floor assembly respectively.
export function addFuelDetails(T, parent) {
  const group = new T.Group()
  group.name = 'fuel'
  group.scale.setScalar(.001)
  parent.add(group)
  const material = (color, metalness, roughness) => new T.MeshStandardMaterial({color, metalness, roughness})
  const steel = material(0xb8c2ca, .83, .26), casting = material(0x969fa7, .68, .44)
  const bright = material(0xe2e4dc, .87, .22), zinc = material(0xb6a37e, .73, .34)
  const seal = material(0x191d21, .02, .63), resin = material(0x34393c, .08, .38)
  const clip = material(0x588180, .07, .38)
  const pump = [-80,345,245], follower = [-55,200,160], hard = [-305,175,290]
  const rail = [-470,-120,-410], hose = [-270,275,430]
  const v = a => new T.Vector3(...a)
  const add = (name, material, geom, center, move) => {
    const m = new T.Mesh(geom,material)
    m.name = name
    m.position.copy(center)
    m.userData.offset = move.map(d => d * .001)
    group.add(m)
    return m
  }
  const box = (name, mat, p, size, move) => add(name,mat,new T.BoxGeometry(...size),v(p),move)
  const rod = (name, mat, a, b, r, move, top=r, sides=20) => {
    const ax = v(b).sub(v(a))
    const m = add(name,mat,new T.CylinderGeometry(top,r,ax.length(),sides),v(a).lerp(v(b),.5),move)
    m.quaternion.setFromUnitVectors(v([0,1,0]),ax.normalize())
  }
  const pipe = (name, mat, pts, r, move) => {
    const curve = new T.CatmullRomCurve3(pts.map(v))
    add(name,mat,new T.TubeGeometry(curve,pts.length*7,r,12,false),v([0,0,0]),move)
  }

  // Compact representation of the pump drive at the gearbox end of cam No. 2.
  const axis = y => [-1529,y,94]
  rod('Fuel pump cam extension',steel,[-1529,882,72],[-1529,882,107],9,follower)
  rod('Fuel pump drive lobe',casting,[-1529,884,84],[-1529,884,104],11,follower)
  rod('Fuel pump roller',bright,[-1529,901,87],[-1529,901,101],6,follower)
  rod('Fuel pump lifter',steel,axis(905),axis(918),11,follower)
  for (const x of [-1553,-1505]) {
    box('Fuel pump mounting ear',casting,[x,905,87],[17,9,42],follower)
    box('Fuel pump carrier foot',casting,[x,875,70],[15,52,10],follower)
    rod('Fuel pump flange bolt',zinc,[x,910,94],[x,917,94],7,pump,7,6)
  }
  box('Fuel pump flange',casting,axis(906),[43,8,32],follower)
  rod('Fuel pump base seal',seal,axis(910),axis(912),15,pump)
  rod('High pressure fuel pump',casting,axis(912),axis(938),16,pump,18)
  rod('Fuel pump damper shoulder',steel,axis(938),axis(943),18,pump,20)
  rod('Fuel pump damper cap',bright,axis(943),axis(956),19,pump,18)
  rod('Fuel pump rolled seam',steel,axis(944),axis(946),20,pump)
  rod('Fuel pump control solenoid',steel,[-1529,919,84],[-1529,916,39],10,pump)
  box('Fuel pump connector',resin,[-1512,918,39],[30,14,15],pump)
  box('Fuel pump plug lock',clip,[-1507,925,39],[8,3,10],pump)

  // Continuation of the supply pipe. The pressure pump and the existing port
  // delivery pipe receive the same low pressure supply, upstream of the pump.
  const tee = [-1481,928,100]
  pipe('Low pressure fuel feed',seal,[[-1168,571,350],[-1193,601,333],[-1218,640,324],
    [-1260,645,322],[-1288,659,318],[-1296,707,281],[-1306,744,159],[-1325,842,111],[-1363,892,100],
    [-1420,915,100],tee,[-1505,928,100]],5.5,hose)
  rod('Fuel feed coupling',resin,[-1168,571,350],[-1181,587,341],9,hose)
  rod('Fuel feed clip',clip,[-1175,580,345],[-1178,583,343],10,hose)
  rod('Fuel feed tee',resin,[-1467,928,100],[-1494,928,100],7.5,hose)
  rod('Fuel pump inlet',steel,[-1504,928,100],[-1520,928,100],7,pump)
  rod('Fuel pump inlet clip',zinc,[-1504,928,100],[-1499,928,100],8,hose)
  pipe('Port rail supply branch',seal,[tee,[-1481,909,101],[-1492,880,110],[-1541,866,110],
    [-1661,866,110],[-1710,864,106],[-1744,841,86],[-1747,835,62],[-1747,835,38]],5.5,hose)
  rod('Port rail quick connector',resin,[-1747,835,38],[-1747,835,60],9,hose)
  rod('Port rail retaining clip',clip,[-1747,835,46],[-1747,835,50],10,hose)

  // Rigid No. 1 delivery pipe with a pair of unions and head attachment.
  rod('Fuel pump outlet',steel,[-1537,924,96],[-1547,924,111],7,pump)
  rod('Pump outlet union nut',zinc,[-1547,924,111],[-1559,924,113],8,hard,8,6)
  pipe('High pressure fuel pipe',bright,[[-1558,924,113],[-1570,917,116],[-1599,897,100],
    [-1684,897,88],[-1711,890,88],[-1727,850,88],[-1767,813,75],[-1767,754,63],
    [-1767,741,52],[-1767,741,35]],3.8,hard)
  rod('Fuel pipe bracket boss',casting,[-1678,844,64],[-1678,897,64],7,hard)
  box('Fuel pipe support',steel,[-1678,897,76],[12,3,27],hard)
  rod('Fuel pipe support bolt',zinc,[-1678,898,64],[-1678,905,64],6,hard,6,6)
  rod('Fuel pipe ferrule',steel,[-1672,897,88],[-1684,897,88],6,hard)
  rod('Direct rail union nut',zinc,[-1767,741,34],[-1767,741,46],9,hard,9,6)
  rod('Direct injection rail',steel,[-1767,741,-319],[-1767,741,34],10,rail)
  rod('Direct rail end plug',casting,[-1767,741,-323],[-1767,741,-317],11,rail)
  rod('Direct rail sensor seat',casting,[-1767,741,-145],[-1782,741,-145],12,rail)
  rod('Direct rail pressure sensor',zinc,[-1782,741,-145],[-1793,741,-145],11,rail,11,6)
  box('Direct rail sensor connector',resin,[-1802,741,-145],[20,14,17],rail)
  box('Direct rail sensor latch',clip,[-1806,749,-145],[8,3,9],rail)
  for (const z of [-295,-195,-95,5]) {
    const move = [-291,-84,-370 + (z+145)*.28]
    const along = t => [-1767+t,741+t*.223,z]
    const mount = z + (z === -95 ? 17 : -17)
    rod('Direct rail mounting boss',casting,[-1775,741,mount],[-1754,741,mount],8,rail)
    rod('Direct rail bolt',zinc,[-1782,741,mount],[-1775,741,mount],7,rail,7,6)
    rod('Direct rail mounting stay',casting,[-1754,741,mount],[-1683,772,mount],5,rail)
    rod('Direct rail socket',casting,along(0),along(21),10,rail)
    rod('Direct injector O ring',seal,along(20),along(23),9,move)
    rod('Direct injector',steel,along(22),along(72),8.5,move)
    rod('Direct injector holder',zinc,along(28),along(35),10,move)
    box('Direct injector connector',resin,[-1707,744,z],[17,17,15],move)
    box('Direct injector latch',clip,[-1707,735,z],[9,3,10],move)
    rod('Direct injector insulator',seal,along(69),along(79),10,move,7)
    rod('Direct injector nozzle',bright,along(79),along(139),5,move,3.4)
    rod('Direct injector tip seal',resin,along(133),along(136),4,move)
    rod('Direct injector tip',steel,along(139),along(144),3.4,move,2)
  }
}
