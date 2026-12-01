// Food pieces in the jar: a small position-based 2D simulation on the jar's cross-section.
// It knows nothing about rendering, sensors or Bluetooth: feed it a tilt angle each frame
// and it reports pieces that leave through the mouth via `onPour`.

import { JAR } from '../config.js'
import { clamp, wrap180, smoothstep, DEG } from '../math.js'

const GRAVITY = 0.45
const DAMPING = 0.985
const SOLVER_ITERATIONS = 2

/**
 * @typedef {object} Particle
 * @property {number} x
 * @property {number} y
 * @property {number} vx
 * @property {number} vy
 * @property {boolean} out     left the jar
 * @property {number} seed     picks shape and color
 * @property {number} depth    0..1, front/back position for 3D rendering
 * @property {number} spin     rolling angle (radians)
 */

export class FoodSim {
  /**
   * @param {ReturnType<import('./jar-shape.js').createJarShape>} shape
   * @param {{ capacity?: number, onPour?: () => void }} [opts]
   */
  constructor(shape, { capacity = JAR.capacity, onPour = () => {} } = {}) {
    this.shape = shape
    this.capacity = capacity
    this.onPour = onPour
    this.r = shape.particleRadius
    /** @type {Particle[]} */
    this.particles = []
    this.gravity = { x: 0, y: 1 }
    this.lidOpen = 0 // 0 closed … 1 open
    this.lidSide = 1 // which way the jar is pouring: +1 right, -1 left
    this.uprightFrames = 0
    this.refillCredit = 0
    this.lastPourAt = -Infinity
    this.neckCredit = 0 // pieces currently allowed through the neck
    this.fillInstantly()
  }

  get insideCount() {
    let n = 0
    for (const p of this.particles) if (!p.out) n++
    return n
  }

  /** Height of the food pile as a fraction of the body height (≈0.66 when full). */
  fillLevel() {
    const ys = this.particles.filter((p) => !p.out).map((p) => p.y).sort((a, b) => a - b)
    const top = ys.length ? ys[Math.min(ys.length - 1, 3)] : this.shape.bot
    return (this.shape.bot - top) / this.shape.bodyH
  }

  /** Stack pieces in the lower body until the jar holds `capacity`; they settle on the next frames. */
  fillInstantly() {
    const { left, bot, width } = this.shape
    const r = this.r
    const cols = Math.floor((width - 2 * r) / (2 * r))
    const inside = this.particles.filter((p) => !p.out)
    for (let k = 0; inside.length < this.capacity; k++) {
      const p = newParticle()
      const row = (k / cols) | 0
      p.x = left + 2 * r + (k % cols) * 2 * r + (row % 2) * r * 0.5
      p.y = bot - r * 1.5 - row * 1.8 * r
      inside.push(p)
    }
    this.particles = inside
  }

  /**
   * Advance one physics frame (60 per second).
   * @param {number} tiltDeg  phone rotation in the screen plane, degrees
   * @param {number} now      milliseconds, for refill timing
   */
  step(tiltDeg, now) {
    const tilt = wrap180(tiltDeg)
    this.updateGravityAndLid(tilt)
    this.refill(tilt, now)
    this.meterNeck(tilt)
    this.integrate()
    for (let i = 0; i < SOLVER_ITERATIONS; i++) {
      this.separate()
      for (const p of this.particles) if (!p.out) this.collideWithJar(p, now)
      for (const p of this.particles) if (!p.out) this.gateNeck(p)
    }
    this.deriveVelocities()
    this.dropFarAway()
  }

  updateGravityAndLid(tilt) {
    const a = clamp(tilt * JAR.tiltGain, -180, 180) * DEG
    this.gravity.x = Math.sin(a)
    this.gravity.y = Math.cos(a)
    const target = clamp((Math.abs(tilt) - JAR.lidOpenFrom) / 18, 0, 1)
    this.lidOpen += (target - this.lidOpen) * 0.15
    if (Math.abs(tilt) > 3 && Math.abs(tilt) < 100) this.lidSide = tilt > 0 ? 1 : -1
  }

  /** Upright with the lid shut for a moment: drop pieces in through the neck until full. */
  refill(tilt, now) {
    const upright = Math.abs(tilt) < JAR.refillUprightDeg && this.lidOpen < 0.05
    this.uprightFrames = upright ? this.uprightFrames + 1 : 0
    if (this.uprightFrames <= JAR.refillDelayFrames || now - this.lastPourAt < JAR.refillAfterPourMs) return
    if (this.insideCount >= this.capacity) { this.refillCredit = 0; return }
    this.refillCredit += JAR.refillRate
    if (this.refillCredit < 1) return
    this.refillCredit -= 1
    const { cx, neckHalf, exitY } = this.shape
    const p = newParticle()
    p.x = cx + (Math.random() * 2 - 1) * (neckHalf - this.r * 1.2)
    p.y = exitY + this.r + 2
    p.vy = 2
    this.particles.push(p)
  }

  /** Food trickles out like through a narrow neck: earn passes at a rate set by how far the jar is tipped. */
  meterNeck(tilt) {
    const jarDeg = Math.abs(clamp(tilt * JAR.tiltGain, -180, 180))
    if (this.lidOpen < 0.5 || jarDeg < JAR.pourFromDeg) { this.neckCredit = Math.min(this.neckCredit, 1); return }
    const u = smoothstep(clamp((jarDeg - JAR.pourFromDeg) / (170 - JAR.pourFromDeg), 0, 1))
    const perSecond = JAR.pourMin + (JAR.pourMax - JAR.pourMin) * u
    // Uneven earning makes pieces come out in small irregular clumps instead of a metronome.
    this.neckCredit = Math.min(this.neckCredit + (perSecond / 60) * (0.3 + 1.4 * Math.random()), 2)
  }

  /** A piece may move up from the body into the neck only with a pass; otherwise it waits at the funnel. */
  gateNeck(p) {
    const { neckBot } = this.shape
    if (p.y >= neckBot) { p.inNeck = false; return }
    if (p.inNeck) return
    if (p.py < neckBot) { p.inNeck = true; return } // came in from above (refill)
    if (this.neckCredit >= 1) { this.neckCredit -= 1; p.inNeck = true; return }
    p.y = neckBot + 0.01
  }

  integrate() {
    for (const p of this.particles) {
      p.px = p.x; p.py = p.y
      p.vx = (p.vx + this.gravity.x * GRAVITY) * DAMPING
      p.vy = (p.vy + this.gravity.y * GRAVITY) * DAMPING
      p.x += p.vx; p.y += p.vy
    }
  }

  /** Push overlapping pieces apart (positions only, no bounce). */
  separate() {
    const ps = this.particles, d0 = 2 * this.r
    for (let i = 0; i < ps.length; i++) {
      const p = ps[i]
      if (p.out) continue
      for (let j = i + 1; j < ps.length; j++) {
        const q = ps[j]
        if (q.out) continue
        const dx = q.x - p.x, dy = q.y - p.y, d2 = dx * dx + dy * dy
        if (d2 >= d0 * d0 || d2 === 0) continue
        const d = Math.sqrt(d2), push = (d0 - d) / 2, nx = dx / d, ny = dy / d
        p.x -= nx * push; p.y -= ny * push
        q.x += nx * push; q.y += ny * push
      }
    }
  }

  collideWithJar(p, now) {
    const { shape, r } = this
    const closed = this.lidOpen < 0.5
    const walls = closed ? shape.closedWalls : shape.openWalls
    if (!insidePolygon(p.x, p.y, shape.outline)) {
      if (!closed && p.y < shape.exitY) {
        p.out = true
        this.lastPourAt = now
        this.onPour(p)
        return
      }
      // Tunnelled through a wall: put it back on the inside of the nearest one.
      let best = null, bestPt = null, bestD = Infinity
      for (const w of walls) {
        const c = closestOnWall(p.x, p.y, w), d = (p.x - c[0]) ** 2 + (p.y - c[1]) ** 2
        if (d < bestD) { bestD = d; best = w; bestPt = c }
      }
      p.x = bestPt[0] + best.nx * r
      p.y = bestPt[1] + best.ny * r
      return
    }
    for (const w of walls) {
      const c = closestOnWall(p.x, p.y, w), dx = p.x - c[0], dy = p.y - c[1], d2 = dx * dx + dy * dy
      if (d2 >= r * r) continue
      const d = Math.sqrt(d2)
      const nx = d > 1e-6 ? dx / d : w.nx, ny = d > 1e-6 ? dy / d : w.ny
      p.x += nx * (r - d); p.y += ny * (r - d)
    }
  }

  /** Velocity = how far a piece really moved after collisions, so packed pieces rest instead of jittering. */
  deriveVelocities() {
    for (const p of this.particles) {
      const dx = p.x - p.px, dy = p.y - p.py
      if (!p.out) { p.vx = dx * 0.98; p.vy = dy * 0.98 }
      if (Math.abs(dx) > 0.2) p.spin += (dx / this.r) * 0.6
    }
  }

  dropFarAway() {
    this.particles = this.particles.filter((p) => !p.out || (p.x > -300 && p.x < 700 && p.y > -500 && p.y < 1200))
  }
}

function newParticle() {
  return {
    x: 0, y: 0, px: 0, py: 0, vx: 0, vy: 0, out: false, inNeck: false,
    seed: (Math.random() * 24) | 0, depth: Math.random(), spin: Math.random() * Math.PI * 2,
    tumbleX: Math.random() * Math.PI, tumbleY: Math.random() * Math.PI,
  }
}

function closestOnWall(px, py, w) {
  const vx = w.b[0] - w.a[0], vy = w.b[1] - w.a[1]
  const t = clamp(((px - w.a[0]) * vx + (py - w.a[1]) * vy) / (vx * vx + vy * vy), 0, 1)
  return [w.a[0] + vx * t, w.a[1] + vy * t]
}

function insidePolygon(x, y, pts) {
  let inside = false
  for (let i = 0, j = pts.length - 1; i < pts.length; j = i++) {
    const [xi, yi] = pts[i], [xj, yj] = pts[j]
    if ((yi > y) !== (yj > y) && x < ((xj - xi) * (y - yi)) / (yj - yi) + xi) inside = !inside
  }
  return inside
}
