// Food pieces as instanced meshes, made to look like real fish food: speckled sinking pellets,
// spirulina sticks and thin, curled tropical flakes in a few irregular cuts.
// The physics is a single cross-section, so each piece inside the jar also gets a
// "back row" twin; that reads as a full 3D jar instead of a flat layer.

import * as THREE from 'three'
import { FOOD_COLORS } from '../config.js'
import { clamp } from '../math.js'

const MAX_INSTANCES = 400
// Geometry per seed % 8: pellets about half the pieces, a stick now and then, the rest flakes.
const SHAPE_OF_SEED = [0, 0, 0, 1, 2, 3, 4, 2]
const PALETTE_OF_SHAPE = ['pellet', 'stick', 'flake', 'flake', 'flake']

/** @param {ReturnType<import('./coords.js').createCoords>} c */
export function createFoodModel(c) {
  const r = c.particleR
  const speckle = speckleTexture()
  const pelletMat = new THREE.MeshPhysicalMaterial({
    map: speckle, bumpMap: speckle, bumpScale: 1.2, roughness: 0.62, metalness: 0, clearcoat: 0.25, clearcoatRoughness: 0.5,
  })
  const flakeMat = new THREE.MeshStandardMaterial({
    map: mottleTexture(), roughness: 0.75, metalness: 0, side: THREE.DoubleSide,
  })
  const geometries = [
    new THREE.SphereGeometry(r * 0.92, 16, 12).scale(1, 0.82, 1),
    new THREE.CapsuleGeometry(r * 0.36, r * 1.5, 4, 10).rotateZ(Math.PI / 2),
    flakeGeometry(r, 11),
    flakeGeometry(r, 29),
    flakeGeometry(r, 47),
  ]
  const group = new THREE.Group()
  const meshes = geometries.map((g, k) => {
    const m = new THREE.InstancedMesh(g, k < 2 ? pelletMat : flakeMat, MAX_INSTANCES)
    m.instanceMatrix.setUsage(THREE.DynamicDrawUsage)
    m.frustumCulled = false
    m.count = 0
    group.add(m)
    return m
  })
  const palettes = Object.fromEntries(Object.entries(FOOD_COLORS).map(([k, list]) => [k, list.map((hex) => new THREE.Color(hex))]))
  const exitDepth = new WeakMap() // depth a piece had when it left the jar
  const m4 = new THREE.Matrix4(), q = new THREE.Quaternion(), e = new THREE.Euler(), v = new THREE.Vector3(), one = new THREE.Vector3(1, 1, 1)
  const col = new THREE.Color()
  let counts = [0, 0, 0, 0, 0]

  function put(seed, x, y, z, rx, ry, rz) {
    const kind = SHAPE_OF_SEED[seed % 8], i = counts[kind]++
    if (i >= MAX_INSTANCES) return
    m4.compose(v.set(x, y, z), q.setFromEuler(e.set(rx, ry, rz)), one)
    meshes[kind].setMatrixAt(i, m4)
    const pal = palettes[PALETTE_OF_SHAPE[kind]]
    col.copy(pal[(seed * 7 + (seed >> 2)) % pal.length]).multiplyScalar(0.82 + ((seed * 13) % 7) * 0.05) // no two quite alike
    meshes[kind].setColorAt(i, col)
  }

  /** Room left for a piece at (x, height), so it never pokes through the glass. */
  function depthLimit(x, hy) {
    const ra = Math.max(0, c.innerRadiusAt(hy) - r)
    return { ra, lim: Math.sqrt(Math.max(0, ra * ra - x * x)) }
  }

  /** @param {import('../physics/food-sim.js').Particle[]} particles */
  function update(particles) {
    counts = [0, 0, 0, 0, 0]
    for (const p of particles) {
      const x = c.x(p.x), y = c.y(p.y)
      if (p.out) {
        if (!exitDepth.has(p)) exitDepth.set(p, 0)
        put(p.seed, x, y, exitDepth.get(p), p.tumbleX, p.tumbleY, p.spin)
        continue
      }
      // The physics walls are the outer glass surface; pull pieces in past the glass thickness.
      const { ra } = depthLimit(x, y)
      const x1 = clamp(x, -ra, ra)
      const { lim } = depthLimit(x1, y)
      const z = (p.depth * 2 - 1) * lim * 0.9
      exitDepth.set(p, z)
      put(p.seed, x1, y, z, p.tumbleX, p.tumbleY, p.spin)
      const x2 = clamp(x1 + (p.depth - 0.5) * r * 1.2, -ra, ra)
      const lim2 = depthLimit(x2, y).lim
      const z2 = clamp(-z * 0.75 - Math.sign(z || 1) * lim2 * 0.35, -lim2 * 0.9, lim2 * 0.9)
      put(p.seed + 5, x2, y + r * 0.15, z2, p.tumbleY, p.tumbleX, -p.spin)
    }
    meshes.forEach((m, k) => {
      m.count = Math.min(counts[k], MAX_INSTANCES)
      m.instanceMatrix.needsUpdate = true
      if (m.instanceColor) m.instanceColor.needsUpdate = true
    })
  }

  return { group, update }
}

/** A thin flake: an irregular polygon lying in the XZ plane, curled a little. */
function flakeGeometry(r, seed) {
  const rnd = lcg(seed)
  const n = 7 + Math.floor(rnd() * 3), shape = new THREE.Shape()
  for (let i = 0; i < n; i++) {
    const a = (i / n) * Math.PI * 2 + (rnd() - 0.5) * 0.5
    const rad = r * (0.65 + rnd() * 0.5)
    const px = Math.cos(a) * rad * 1.15, py = Math.sin(a) * rad * 0.9
    if (i) shape.lineTo(px, py); else shape.moveTo(px, py)
  }
  const g = new THREE.ShapeGeometry(shape).rotateX(-Math.PI / 2)
  const curl = (rnd() - 0.5) * 0.9 / r, twist = (rnd() - 0.5) * 0.6 / r
  const p = g.attributes.position
  for (let i = 0; i < p.count; i++) {
    const x = p.getX(i), z = p.getZ(i)
    p.setY(i, (x * x - z * z * 0.4) * curl + x * z * twist)
  }
  g.computeVertexNormals()
  // ShapeGeometry's UVs are in shape units: bring them to 0..1 for the texture.
  const uv = g.attributes.uv
  for (let i = 0; i < uv.count; i++) uv.setXY(i, uv.getX(i) / (r * 4) + 0.5, uv.getY(i) / (r * 4) + 0.5)
  return g
}

/** Light grey-white base with darker and lighter specks: tints into a grainy pellet. */
function speckleTexture() {
  const cv = document.createElement('canvas')
  cv.width = 128; cv.height = 64
  const g = cv.getContext('2d'), rnd = lcg(5)
  g.fillStyle = '#f2f2f2'
  g.fillRect(0, 0, 128, 64)
  for (let i = 0; i < 420; i++) {
    const v = rnd() < 0.75 ? 120 + rnd() * 90 : 250
    g.fillStyle = `rgba(${v},${v},${v},${0.35 + rnd() * 0.5})`
    g.beginPath()
    g.arc(rnd() * 128, rnd() * 64, 0.5 + rnd() * 1.4, 0, Math.PI * 2)
    g.fill()
  }
  const t = new THREE.CanvasTexture(cv)
  t.colorSpace = THREE.SRGBColorSpace
  t.wrapS = t.wrapT = THREE.RepeatWrapping
  return t
}

/** Soft blotches and fine grain, like the pressed layers of a flake. */
function mottleTexture() {
  const cv = document.createElement('canvas')
  cv.width = cv.height = 64
  const g = cv.getContext('2d'), rnd = lcg(9)
  g.fillStyle = '#ffffff'
  g.fillRect(0, 0, 64, 64)
  for (let i = 0; i < 26; i++) {
    const x = rnd() * 64, y = rnd() * 64, rad = 3 + rnd() * 9, v = 175 + rnd() * 60
    const gr = g.createRadialGradient(x, y, 0, x, y, rad)
    gr.addColorStop(0, `rgba(${v},${v},${v},0.55)`)
    gr.addColorStop(1, 'rgba(255,255,255,0)')
    g.fillStyle = gr
    g.fillRect(x - rad, y - rad, rad * 2, rad * 2)
  }
  for (let i = 0; i < 160; i++) {
    const v = rnd() < 0.5 ? 150 : 255
    g.fillStyle = `rgba(${v},${v},${v},0.5)`
    g.fillRect(rnd() * 64, rnd() * 64, 1, 1)
  }
  const t = new THREE.CanvasTexture(cv)
  t.colorSpace = THREE.SRGBColorSpace
  return t
}

function lcg(seed) {
  let s = seed >>> 0
  return () => ((s = (s * 1664525 + 1013904223) >>> 0) / 4294967296)
}
