// Food pieces as instanced meshes: round pellets, capsule granules and flakes.
// The physics is a single cross-section, so each piece inside the jar also gets a
// "back row" twin; that reads as a full 3D jar instead of a flat layer.

import * as THREE from 'three'
import { FOOD_COLORS } from '../config.js'
import { clamp } from '../math.js'

const MAX_INSTANCES = 400
const SHAPE_OF_SEED = [0, 0, 1, 2] // pellets are twice as common

/** @param {ReturnType<import('./coords.js').createCoords>} c */
export function createFoodModel(c) {
  const r = c.particleR
  const material = new THREE.MeshPhysicalMaterial({ roughness: 0.45, metalness: 0, clearcoat: 0.5, clearcoatRoughness: 0.35 })
  const geometries = [
    new THREE.SphereGeometry(r * 0.95, 14, 10),
    new THREE.CapsuleGeometry(r * 0.55, r * 0.95, 4, 10).rotateZ(Math.PI / 2),
    new THREE.DodecahedronGeometry(r * 1.05, 0).scale(1, 0.34, 1),
  ]
  const group = new THREE.Group()
  const meshes = geometries.map((g) => {
    const m = new THREE.InstancedMesh(g, material, MAX_INSTANCES)
    m.instanceMatrix.setUsage(THREE.DynamicDrawUsage)
    m.frustumCulled = false
    m.count = 0
    group.add(m)
    return m
  })
  const colors = FOOD_COLORS.map((hex) => new THREE.Color(hex))
  const exitDepth = new WeakMap() // depth a piece had when it left the jar
  const m4 = new THREE.Matrix4(), q = new THREE.Quaternion(), e = new THREE.Euler(), v = new THREE.Vector3(), one = new THREE.Vector3(1, 1, 1)
  let counts = [0, 0, 0]

  function put(seed, x, y, z, rx, ry, rz) {
    const kind = SHAPE_OF_SEED[seed % 4], i = counts[kind]++
    if (i >= MAX_INSTANCES) return
    m4.compose(v.set(x, y, z), q.setFromEuler(e.set(rx, ry, rz)), one)
    meshes[kind].setMatrixAt(i, m4)
    meshes[kind].setColorAt(i, colors[(seed * 7 + (seed >> 2)) % colors.length])
  }

  /** Room left for a piece at (x, height), so it never pokes through the glass. */
  function depthLimit(x, hy) {
    const ra = Math.max(0, c.innerRadiusAt(hy) - r)
    return { ra, lim: Math.sqrt(Math.max(0, ra * ra - x * x)) }
  }

  /** @param {import('../physics/food-sim.js').Particle[]} particles */
  function update(particles) {
    counts = [0, 0, 0]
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
