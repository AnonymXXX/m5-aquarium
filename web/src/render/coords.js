// Maps the physics cross-section (pixels, y down) to 3D (jar radius 1, base at y = 0, y up),
// and exposes the jar's 3D dimensions used by the models.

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
  const shoulderStart = y(shape.shoulderStartY)

  /** Outer radius of the bottle at height `hy`: the same profile the physics walls follow. */
  const outerRadiusAt = (hy) => shape.halfWidthAt(shape.bot - hy / scale) * scale

  return {
    scale, x, y, bodyR, neckR, rimR, h, shoulderStart,
    cornerR: shape.cornerR * scale,
    particleR: shape.particleRadius * scale,
    outerRadiusAt,
    innerRadiusAt: (hy) => outerRadiusAt(hy) - GLASS_THICKNESS,
  }
}
