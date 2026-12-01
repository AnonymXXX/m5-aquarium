// The jar's 2D cross-section in "physics pixels" (y grows downward).
// Body + sloped shoulder + neck: the slope lets the last pieces slide out instead of
// getting stuck in square shoulder corners. The 3D glass is lathed from `halfWidthAt`,
// so food in the physics never sits outside the glass you see.

import { smoothstep } from '../math.js'

const SHOULDER_STEPS = 8

/**
 * @typedef {[number, number]} Point
 * @typedef {{ a: Point, b: Point, nx: number, ny: number }} Wall  inward-facing normal
 */

export function createJarShape({ width = 240, centerX = 200, bottom = 640 } = {}) {
  const bw = width
  const rimH = bw * 0.08
  const neckHalf = bw * 0.18
  const neckH = bw * 0.1
  const shoulderH = bw * 0.34
  const bodyH = bw * 0.92
  const cornerR = bw * 0.16

  const cx = centerX
  const bot = bottom
  const shoulderY = bot - bodyH
  const neckBot = shoulderY - shoulderH
  const mouthY = neckBot - neckH
  const exitY = mouthY - rimH // food leaves the jar past the top of the rim
  const left = cx - bw / 2
  const right = cx + bw / 2
  const shoulderStartY = shoulderY + bw * 0.04 // the curve eases in a little below the shoulder ring

  /** Half the jar's outer width at height `py`: body, eased shoulder, then neck. */
  const halfWidthAt = (py) => {
    if (py >= shoulderStartY) return bw / 2
    if (py <= neckBot) return neckHalf
    return bw / 2 + (neckHalf - bw / 2) * smoothstep((shoulderStartY - py) / (shoulderStartY - neckBot))
  }
  /** Shoulder points from the neck down to the body, on the side `sign` (-1 left, +1 right). */
  const shoulder = (sign) => {
    const pts = []
    for (let i = 0; i <= SHOULDER_STEPS; i++) {
      const py = neckBot + ((shoulderStartY - neckBot) * i) / SHOULDER_STEPS
      pts.push([cx + sign * halfWidthAt(py), py])
    }
    return pts
  }

  /** @type {Point[]} outline, open at the mouth; bottom corners approximated by short segments */
  const outline = [[cx - neckHalf, exitY], ...shoulder(-1), [left, bot - cornerR]]
  for (let i = 1; i < 6; i++) {
    const a = Math.PI - (i * Math.PI) / 12
    outline.push([left + cornerR + cornerR * Math.cos(a), bot - cornerR + cornerR * Math.sin(a)])
  }
  outline.push([left + cornerR, bot], [right - cornerR, bot])
  for (let i = 1; i < 6; i++) {
    const a = Math.PI / 2 - (i * Math.PI) / 12
    outline.push([right - cornerR + cornerR * Math.cos(a), bot - cornerR + cornerR * Math.sin(a)])
  }
  outline.push([right, bot - cornerR], ...shoulder(1).reverse(), [cx + neckHalf, exitY])

  const center = [cx, (shoulderY + bot) / 2]
  /** @returns {Wall} */
  const wall = (a, b) => {
    const vx = b[0] - a[0], vy = b[1] - a[1], len = Math.hypot(vx, vy)
    let nx = -vy / len, ny = vx / len
    if ((center[0] - a[0]) * nx + (center[1] - a[1]) * ny < 0) { nx = -nx; ny = -ny }
    return { a, b, nx, ny }
  }
  const openWalls = []
  for (let i = 0; i + 1 < outline.length; i++) openWalls.push(wall(outline[i], outline[i + 1]))
  const lidWall = wall(outline[outline.length - 1], outline[0])

  return {
    width: bw, rimH, neckHalf, neckH, shoulderH, bodyH, cornerR,
    cx, bot, shoulderY, shoulderStartY, neckBot, mouthY, exitY, left, right,
    halfWidthAt,
    outline,
    openWalls,
    closedWalls: openWalls.concat([lidWall]),
    /** Radius of one piece of food. */
    particleRadius: bw / 24,
  }
}
