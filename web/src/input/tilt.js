// Phone tilt in the screen plane (degrees, -180..180), from the accelerometer,
// or the orientation sensor when the accelerometer gives nothing.

import { clamp, wrap180 } from '../math.js'

const SENSOR_TIMEOUT_MS = 500
const NOISE_DEG = 2 // smaller changes are mostly sensor noise: follow them slowly

export class TiltInput {
  constructor() {
    this.value = 0
    this.sign = 0 // accelerometer sign convention differs between browsers; detected on first reading
    this.lastMotionAt = 0
    this.lastOrientationAt = 0
    window.addEventListener('devicemotion', (e) => this.onMotion(e))
    window.addEventListener('deviceorientation', (e) => this.onOrientation(e))
  }

  sensorAlive(now = performance.now()) {
    return now - this.lastMotionAt < SENSOR_TIMEOUT_MS || now - this.lastOrientationAt < SENSOR_TIMEOUT_MS
  }

  /** Call once per physics frame. Without sensor data the jar eases back upright. */
  update() {
    if (!this.sensorAlive()) this.follow(0)
    return this.value
  }

  follow(target) {
    const diff = wrap180(target - this.value)
    this.value += diff * (Math.abs(diff) < NOISE_DEG ? 0.03 : 0.3)
  }

  onMotion(e) {
    const g = e.accelerationIncludingGravity
    if (!g || g.x == null) return
    this.lastMotionAt = performance.now()
    if (!this.sign) {
      // Per spec the reading points "up" (y ≈ +9.8 when held upright); some browsers flip it.
      if (Math.abs(g.y) > 3) this.sign = g.y > 0 ? -1 : 1
      else if (Math.abs(g.z || 0) > 3) this.sign = g.z > 0 ? -1 : 1
      else this.sign = -1
    }
    // Real gravity direction in device axes; works held upright, flat, or upside down.
    const dx = this.sign * g.x, dy = this.sign * g.y, dz = this.sign * (g.z || 0)
    const vertical = Math.hypot(dy, dz) * (-dy - dz >= 0 ? 1 : -1)
    this.follow((Math.atan2(dx, vertical) * 180) / Math.PI)
  }

  onOrientation(e) {
    if (e.gamma == null || performance.now() - this.lastMotionAt < SENSOR_TIMEOUT_MS) return
    this.lastOrientationAt = performance.now()
    this.follow(clamp(e.gamma, -90, 90))
  }

  /** iOS needs an explicit permission request from a user gesture. */
  static async requestPermission() {
    try {
      if (typeof DeviceMotionEvent !== 'undefined' && DeviceMotionEvent.requestPermission) await DeviceMotionEvent.requestPermission()
      if (typeof DeviceOrientationEvent !== 'undefined' && DeviceOrientationEvent.requestPermission) await DeviceOrientationEvent.requestPermission()
    } catch {}
  }
}
