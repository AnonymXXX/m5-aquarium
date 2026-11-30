// The jar's 2D cross-section in "physics pixels" (y grows downward).
// Body + sloped shoulder + neck: the slope lets the last pieces slide out instead of
// getting stuck in square shoulder corners.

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

  /** @type {Point[]} outline, open at the mouth; bottom corners approximated by short segments */
  const outline = [[cx - neckHalf, exitY], [cx - neckHalf, neckBot], [left, shoulderY], [left, bot - cornerR]]
  for (let i = 1; i < 6; i++) {
    const a = Math.PI - (i * Math.PI) / 12
    outline.push([left + cornerR + cornerR * Math.cos(a), bot - cornerR + cornerR * Math.sin(a)])
  }
  outline.push([left + cornerR, bot], [right - cornerR, bot])
  for (let i = 1; i < 6; i++) {
    const a = Math.PI / 2 - (i * Math.PI) / 12
    outline.push([right - cornerR + cornerR * Math.cos(a), bot - cornerR + cornerR * Math.sin(a)])
  }
  outline.push([right, bot - cornerR], [right, shoulderY], [cx + neckHalf, neckBot], [cx + neckHalf, exitY])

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
    cx, bot, shoulderY, neckBot, mouthY, exitY, left, right,
    outline,
    openWalls,
    closedWalls: openWalls.concat([lidWall]),
    /** Radius of one piece of food. */
    particleRadius: bw / 24,
  }
}
