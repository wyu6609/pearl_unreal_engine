// U.S. 2022 RAV4 Hybrid SE, owner's manual p. 666 and U.S. brochure p. 26.
// All values in Pearl's metre frame. Track is the distance between tire
// centre planes. It excludes the tread width and is independent of wheelbase.
const front = (1.600 - 1.610) / 2
const rear = (1.619 - 1.610) / 2
const hub = new Set(['Axle stub', 'Wheel bearing', 'Hub flange', 'Axle nut', 'Wheel stud'])
const fittings = new Set(['Caliper banjo', 'Banjo bolt', 'Parking actuator connector'])

function step(point) {
  return Math.sign(point.z) * (point.x < 0 ? front : rear)
}

function rigid(point) {
  point.z += step(point)
}

// Pearl's cylindrical bearing carrier joins the fixed knuckle at 714 mm
// to the rotating stack at 771 mm. Keep the inboard end and bore unchanged.
// The stub still engages the outer CV joint on all four corners.
function carrier(point) {
  const t = Math.max(0, Math.min(1, (Math.abs(point.z) - 0.714) / 0.057))
  point.z += t * step(point)
}

// Drape the short flexible span while retaining the exact hard-line endpoints
// and the rigid ends of each fitting. Transform the normals by the inverse
// transpose of this one-dimensional displacement along the lateral axis.
function flexible(point, normal) {
  const t = (Math.abs(point.z) - 0.670) / 0.030
  if (t <= 0) return
  if (t >= 1) return rigid(point)
  const delta = step(point)
  normal.z /= 1 + Math.sign(point.z) * delta * 6 * t * (1 - t) / 0.030
  normal.normalize()
  point.z += delta * t * t * (3 - 2 * t)
}

// Work after each garage part's world transform, before writing or spreading.
// Keep the strut, steering pivot, inboard CV, axle centres and body intact.
export function trackCorrection(id, name) {
  if (id === 'wheels' || id === 'brakes') return rigid
  if (id === 'suspension' || id === 'rearLinks' || id === 'rearAxle') {
    if (hub.has(name)) return rigid
    if (name === 'Bearing carrier') return carrier
  }
  if (id === 'brakeControl') {
    if (fittings.has(name) || name.endsWith(' speed pickup')) return rigid
    if (/ (flex hose|wheel speed lead|parking actuator lead)$/.test(name)) return flexible
  }
}
