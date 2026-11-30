// Maps the physics cross-section (pixels, y down) to 3D (jar radius 1, base at y = 0, y up),
// and exposes the jar's 3D dimensions used by the models.

import { smoothstep } from '../math.js'

export const GLASS_THICKNESS = 0.035

export function createCoords(shape) {
  const scale = 2 / shape.width
  const x = (px) => (px - shape.cx) * scale
  const y = (py) => (shape.bot - py) * scale

  const bodyR = 1
  const neckR = shape.neckHalf * scale
  const rimR = (shape.neckHalf + shape.width * 0.035) * scale
  const h = {
    shoulder: y(shape.shoulderY),
    neck: y(shape.neckBot),
    mouth: y(shape.mouthY),
    exit: y(shape.exitY),
  }
  const shoulderStart = h.shoulder - 0.08

  /** Outer radius of the bottle at height `hy` (the sloped shoulder is eased at both ends). */
  const outerRadiusAt = (hy) => {
    if (hy <= shoulderStart) return bodyR
    if (hy >= h.neck) return neckR
    return bodyR + (neckR - bodyR) * smoothstep((hy - shoulderStart) / (h.neck - shoulderStart))
  }

  return {
    scale, x, y, bodyR, neckR, rimR, h, shoulderStart,
    cornerR: shape.cornerR * scale,
    particleR: shape.particleRadius * scale,
    outerRadiusAt,
    innerRadiusAt: (hy) => outerRadiusAt(hy) - GLASS_THICKNESS,
  }
}
