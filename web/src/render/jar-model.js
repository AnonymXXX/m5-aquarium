// The glass jar: lathed glass shell, fresnel edge glow, neon rings, threaded rim,
// knurled flip-top lid, and the holographic pedestal.

import * as THREE from 'three'
import { NEON } from '../config.js'
import { GLASS_THICKNESS } from './coords.js'

const CYAN = new THREE.Color(NEON.cyan)
const MAGENTA = new THREE.Color(NEON.magenta)
const PURPLE = new THREE.Color(NEON.purple)

/** Unlit, over-bright material: anything above 1.0 gets picked up by the bloom pass. */
export const neon = (color, k = 3) => new THREE.MeshBasicMaterial({ color: color.clone().multiplyScalar(k), toneMapped: false })

/** @param {ReturnType<import('./coords.js').createCoords>} c */
export function createJarModel(c) {
  const group = new THREE.Group()
  const glass = new THREE.MeshPhysicalMaterial({
    color: 0xffffff, metalness: 0, roughness: 0.03, transmission: 1, thickness: 0.12, ior: 1.48,
    attenuationColor: new THREE.Color(0x9ff8ff), attenuationDistance: 2.5,
    clearcoat: 1, clearcoatRoughness: 0.03, specularIntensity: 0.7, envMapIntensity: 0.7,
  })

  const outer = outerProfile(c)
  group.add(new THREE.Mesh(new THREE.LatheGeometry(shellProfile(outer, c), 96), glass))
  const glow = new THREE.Mesh(new THREE.LatheGeometry(outer.map((p) => new THREE.Vector2(p.x * 1.004, p.y)), 96), fresnelMaterial(CYAN))
  glow.renderOrder = 5
  group.add(glow)

  group.add(
    ring(c.bodyR - c.cornerR * 0.25, 0.045, 0.012, neon(CYAN, 3.2)),
    ring(c.bodyR + 0.005, c.h.shoulder - 0.1, 0.008, neon(MAGENTA, 2.6)),
    ring(c.neckR + 0.006, c.h.neck + 0.02, 0.008, neon(CYAN, 2.6)),
    threadedRim(c, glass),
    ring(c.rimR + 0.004, c.h.exit, 0.01, neon(CYAN, 3.4)),
    scaleMarks(c),
  )

  const light = new THREE.PointLight(0x9ff8ff, 0.9, 3.2, 2)
  light.position.set(0, 1.3, 0.2)
  group.add(light)

  const lid = createLid(c)
  const pedestal = createPedestal()
  group.add(lid.pivot, pedestal.group)

  // Invisible cylinder over body, neck and lid: tapping anywhere on the jar hits it.
  const top = c.h.exit + 0.25
  const hitArea = new THREE.Mesh(new THREE.CylinderGeometry(c.bodyR * 1.05, c.bodyR * 1.05, top, 24), new THREE.MeshBasicMaterial())
  hitArea.position.y = top / 2
  hitArea.visible = false
  group.add(hitArea)
  const raycaster = new THREE.Raycaster(), ndc = new THREE.Vector2()

  return {
    group,
    /** Screen-space hit test against the whole jar. */
    hit(clientX, clientY, camera) {
      ndc.set((clientX / window.innerWidth) * 2 - 1, -(clientY / window.innerHeight) * 2 + 1)
      raycaster.setFromCamera(ndc, camera)
      return raycaster.intersectObject(hitArea, false).length > 0
    },
    /** @param {number} open 0..1  @param {number} side +1 pours right, -1 left  @param {number} sec */
    update(open, side, sec) {
      lid.set(open, side)
      pedestal.update(sec)
      light.intensity = 0.8 + Math.sin(sec * 1.7) * 0.12
    },
  }
}

function outerProfile(c) {
  const pts = [new THREE.Vector2(0.001, 0)]
  for (let i = 0; i <= 8; i++) {
    const a = -Math.PI / 2 + (i / 8) * (Math.PI / 2)
    pts.push(new THREE.Vector2(c.bodyR - c.cornerR + c.cornerR * Math.cos(a), c.cornerR + c.cornerR * Math.sin(a)))
  }
  const steps = 7
  for (let i = 0; i <= steps; i++) {
    const hy = c.shoulderStart + ((c.h.neck + 0.02 - c.shoulderStart) * i) / steps
    pts.push(new THREE.Vector2(c.outerRadiusAt(hy), hy))
  }
  pts.push(new THREE.Vector2(c.neckR, c.h.mouth))
  return pts
}

/** Closed glass wall with thickness: up the outside, fold over at the mouth, down the inside. */
function shellProfile(outer, c) {
  const pts = outer.slice()
  pts.push(new THREE.Vector2(c.neckR - GLASS_THICKNESS, c.h.mouth))
  for (let i = outer.length - 2; i >= 1; i--) {
    const p = outer[i]
    pts.push(new THREE.Vector2(Math.max(0.001, p.x - GLASS_THICKNESS), Math.max(GLASS_THICKNESS * 1.5, p.y)))
  }
  pts.push(new THREE.Vector2(0.001, GLASS_THICKNESS * 1.5))
  return pts
}

/** Brighter towards grazing angles, like a neon outline around the silhouette. */
function fresnelMaterial(color) {
  return new THREE.ShaderMaterial({
    uniforms: { uColor: { value: color.clone() }, uPower: { value: 3.0 }, uGain: { value: 1.3 } },
    vertexShader: /* glsl */ `
      varying vec3 vN; varying vec3 vV;
      void main() {
        vec4 mv = modelViewMatrix * vec4(position, 1.0);
        vN = normalize(normalMatrix * normal); vV = normalize(-mv.xyz);
        gl_Position = projectionMatrix * mv;
      }`,
    fragmentShader: /* glsl */ `
      uniform vec3 uColor; uniform float uPower; uniform float uGain;
      varying vec3 vN; varying vec3 vV;
      void main() {
        float f = pow(1.0 - abs(dot(normalize(vN), normalize(vV))), uPower);
        gl_FragColor = vec4(uColor * f * uGain, f);
      }`,
    transparent: true, blending: THREE.AdditiveBlending, depthWrite: false,
  })
}

function ring(radius, y, tube, material, arc = Math.PI * 2) {
  const m = new THREE.Mesh(new THREE.TorusGeometry(radius, tube, 10, 120, arc), material)
  m.rotation.x = Math.PI / 2
  m.position.y = y
  return m
}

function threadedRim(c, glass) {
  const h0 = c.h.mouth - 0.01, h1 = c.h.exit, turns = 4
  const pts = [new THREE.Vector2(c.neckR - GLASS_THICKNESS, h0), new THREE.Vector2(c.rimR - 0.015, h0)]
  for (let i = 0; i <= turns * 2; i++) pts.push(new THREE.Vector2(c.rimR + (i % 2 ? 0.012 : -0.008), h0 + ((h1 - h0) * i) / (turns * 2)))
  pts.push(new THREE.Vector2(c.neckR - GLASS_THICKNESS, h1), new THREE.Vector2(c.neckR - GLASS_THICKNESS, h0))
  return new THREE.Mesh(new THREE.LatheGeometry(pts, 72), glass)
}

function scaleMarks(c) {
  const g = new THREE.Group(), m = neon(CYAN, 1.4), angle = 0.62, r = c.bodyR + 0.004
  for (let i = 1; i <= 5; i++) {
    const mark = new THREE.Mesh(new THREE.BoxGeometry(i % 2 ? 0.1 : 0.17, 0.008, 0.004), m)
    mark.position.set(Math.sin(angle) * r, 0.2 + ((c.h.shoulder - 0.45) * i) / 5, Math.cos(angle) * r)
    mark.rotation.y = angle
    g.add(mark)
  }
  return g
}

/** Flip-top lid hinged on the side away from the pour. */
function createLid(c) {
  const R = c.rimR + 0.03, H = 0.2
  const geo = new THREE.CylinderGeometry(R, R, H, 96, 1)
  const pos = geo.attributes.position
  for (let i = 0; i < pos.count; i++) { // knurling: alternate ridges around the side
    const x = pos.getX(i), z = pos.getZ(i)
    if (Math.hypot(x, z) > R * 0.99) {
      const k = 1 + 0.03 * Math.sign(Math.sin(Math.atan2(x, z) * 24))
      pos.setX(i, x * k); pos.setZ(i, z * k)
    }
  }
  geo.computeVertexNormals()
  const cap = new THREE.Group()
  cap.add(new THREE.Mesh(geo, new THREE.MeshPhysicalMaterial({
    color: 0x5a1aa8, metalness: 0.55, roughness: 0.28, clearcoat: 1, clearcoatRoughness: 0.1, emissive: 0x2a0066, emissiveIntensity: 0.6,
  })))
  const edge = neon(PURPLE, 3.2), accent = neon(MAGENTA, 2.4)
  cap.add(ring(R * 1.03, H / 2, 0.009, edge), ring(R * 1.03, -H / 2, 0.009, edge), ring(R * 0.55, H / 2 + 0.002, 0.006, accent))
  const dot = new THREE.Mesh(new THREE.CircleGeometry(0.035, 24), accent)
  dot.rotation.x = -Math.PI / 2
  dot.position.y = H / 2 + 0.003
  cap.add(dot)

  const pivot = new THREE.Group()
  pivot.add(cap)
  return {
    pivot,
    set(open, side) {
      pivot.position.set(-side * R, c.h.exit, 0)
      cap.position.set(side * R, H / 2, 0)
      pivot.rotation.z = side * open * 2.0
    },
  }
}

function createPedestal() {
  const group = new THREE.Group()
  const glow = new THREE.Mesh(new THREE.PlaneGeometry(4.2, 4.2), new THREE.MeshBasicMaterial({
    map: radialGlowTexture(), transparent: true, blending: THREE.AdditiveBlending, depthWrite: false, toneMapped: false,
  }))
  glow.rotation.x = -Math.PI / 2
  glow.position.y = -0.03
  const disc = new THREE.Mesh(new THREE.CylinderGeometry(1.28, 1.36, 0.06, 96),
    new THREE.MeshPhysicalMaterial({ color: 0x0a0d18, metalness: 0.8, roughness: 0.35, clearcoat: 1 }))
  disc.position.y = -0.06
  const dashes = new THREE.Group() // segmented ring that slowly turns
  for (let i = 0; i < 6; i++) {
    const seg = ring(1.55, 0, 0.008, neon(i % 2 ? MAGENTA : CYAN, 2.4), Math.PI / 5)
    seg.rotation.z = (i * Math.PI) / 3
    dashes.add(seg)
  }
  dashes.position.y = -0.05
  group.add(glow, disc, ring(1.36, -0.03, 0.01, neon(CYAN, 3)), dashes)
  return { group, update: (sec) => { dashes.rotation.y = sec * 0.25 } }
}

function radialGlowTexture() {
  const cv = document.createElement('canvas')
  cv.width = cv.height = 256
  const g = cv.getContext('2d'), gr = g.createRadialGradient(128, 128, 0, 128, 128, 128)
  gr.addColorStop(0, 'rgba(63,246,255,0.55)')
  gr.addColorStop(0.45, 'rgba(63,246,255,0.18)')
  gr.addColorStop(0.7, 'rgba(255,43,214,0.08)')
  gr.addColorStop(1, 'rgba(0,0,0,0)')
  g.fillStyle = gr
  g.fillRect(0, 0, 256, 256)
  const tex = new THREE.CanvasTexture(cv)
  tex.colorSpace = THREE.SRGBColorSpace
  return tex
}
