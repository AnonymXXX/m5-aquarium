// Background: the jar stands at the bottom of a dark sea, like the CoreS3 tank it feeds.
// A wall of deep water with slow light shafts from the surface, a seabed with moving caustics,
// soft bubbles and plankton drifting up, and a few neon line-art fish (the tank's own drawings,
// web/img/fish) swimming past far behind.

import * as THREE from 'three'

const WALL_Z = -7, FLOOR_Y = -0.1

/** @param {{ fish?: string[] }} opts  species ids for the fish swimming past (img/fish/<id>.png) */
export function createBackdrop({ fish = [] } = {}) {
  const group = new THREE.Group()
  const time = { value: 0 }

  const wall = new THREE.Mesh(new THREE.PlaneGeometry(34, 20), new THREE.ShaderMaterial({
    uniforms: { uTime: time },
    vertexShader: /* glsl */ `varying vec2 vUv; void main() { vUv = uv; gl_Position = projectionMatrix * modelViewMatrix * vec4(position, 1.0); }`,
    fragmentShader: /* glsl */ `
      uniform float uTime; varying vec2 vUv;
      void main() {
        float y = vUv.y;
        vec3 col = mix(vec3(0.0, 0.012, 0.03), vec3(0.01, 0.13, 0.2), pow(clamp((y - 0.3) / 0.7, 0.0, 1.0), 1.4));
        // Light shafts from the surface, leaning a little and swaying slowly.
        float x = vUv.x + (1.0 - y) * 0.18;
        float rays = pow(0.5 + 0.5 * sin(x * 22.0 + sin(uTime * 0.23) * 1.6), 10.0) * 0.7
                   + pow(0.5 + 0.5 * sin(x * 37.0 - uTime * 0.17 + 1.3), 14.0) * 0.5
                   + pow(0.5 + 0.5 * sin(x * 13.0 + uTime * 0.11 + 4.0), 8.0) * 0.4;
        rays *= smoothstep(0.42, 1.0, y) * (0.75 + 0.25 * sin(uTime * 0.7 + x * 5.0));
        col += vec3(0.16, 0.6, 0.68) * rays * 0.22;
        // The surface far above: a faint shimmering band.
        col += vec3(0.1, 0.45, 0.55) * smoothstep(0.82, 1.0, y) * (0.08 + 0.05 * sin(x * 60.0 + uTime * 1.3));
        col *= 1.0 - 0.55 * smoothstep(0.2, 0.55, abs(vUv.x - 0.5));
        gl_FragColor = vec4(col, 1.0);
      }`,
    depthWrite: false,
  }))
  wall.position.set(0, 3, WALL_Z)

  const floor = new THREE.Mesh(new THREE.PlaneGeometry(34, 18), new THREE.ShaderMaterial({
    uniforms: { uTime: time },
    vertexShader: /* glsl */ `varying vec3 vW; void main() { vec4 w = modelMatrix * vec4(position, 1.0); vW = w.xyz; gl_Position = projectionMatrix * viewMatrix * w; }`,
    fragmentShader: /* glsl */ `
      uniform float uTime; varying vec3 vW;
      // Caustics: a few travelling sine waves; where they cancel out, thin bright lines remain.
      float layer(vec2 p, float t) {
        float v = sin(p.x * 1.3 + t) + sin(p.y * 1.7 - t * 0.8) + sin((p.x + p.y) * 1.1 + t * 1.3)
                + sin(length(p - vec2(sin(t * 0.3) * 3.0, cos(t * 0.2) * 3.0)) * 1.9 - t);
        return pow(1.0 - clamp(abs(v) * 0.25, 0.0, 1.0), 7.0);
      }
      float caustic(vec2 p, float t) { return layer(p * 1.6, t) * 0.6 + layer(p * 2.7 + 7.0, t * 1.2) * 0.4; }
      void main() {
        float r = length(vW.xz - vec2(0.0, 0.3));
        float near = 1.0 - smoothstep(1.2, 5.5, r);
        float c = caustic(vW.xz, uTime * 0.5);
        vec3 col = vec3(0.006, 0.04, 0.055) * (0.4 + near) + vec3(0.14, 0.6, 0.65) * c * 0.35 * near;
        col = mix(col, vec3(0.0, 0.012, 0.03), smoothstep(3.5, 6.5, r)); // into the dark water behind
        gl_FragColor = vec4(col, 1.0);
      }`,
    depthWrite: false,
  }))
  floor.rotation.x = -Math.PI / 2
  floor.position.set(0, FLOOR_Y, -1)

  // Bubbles (a ring with a catch-light) and plankton (soft dots), rising and swaying.
  const n = 160, pos = new Float32Array(n * 3), seed = new Float32Array(n * 4)
  for (let i = 0; i < n; i++) {
    pos.set([(Math.random() - 0.5) * 11, Math.random() * 9, -Math.random() * 6 - 0.8], i * 3)
    const bubble = Math.random() < 0.3
    seed.set([bubble ? 1 : 0, bubble ? 6 + Math.random() * 10 : 2 + Math.random() * 6, bubble ? 0.25 + Math.random() * 0.25 : 0.04 + Math.random() * 0.08, Math.random() * 6.28], i * 4)
  }
  const geo = new THREE.BufferGeometry()
  geo.setAttribute('position', new THREE.BufferAttribute(pos, 3))
  geo.setAttribute('seed', new THREE.BufferAttribute(seed, 4)) // kind, size, rise speed, phase
  const motes = new THREE.Points(geo, new THREE.ShaderMaterial({
    uniforms: { uTime: time, uPx: { value: Math.min(window.devicePixelRatio || 1, 2) } },
    vertexShader: /* glsl */ `
      uniform float uTime, uPx; attribute vec4 seed; varying float vKind, vFade;
      void main() {
        vec3 p = position;
        p.y = mod(p.y + uTime * seed.z, 9.0) - 1.0;
        p.x += sin(uTime * 0.5 + seed.w) * 0.12 * (1.0 + seed.x);
        vKind = seed.x;
        vFade = smoothstep(-1.0, 0.0, p.y) * (1.0 - smoothstep(6.5, 8.0, p.y));
        vec4 mv = modelViewMatrix * vec4(p, 1.0);
        gl_PointSize = seed.y * uPx * (6.0 / -mv.z);
        gl_Position = projectionMatrix * mv;
      }`,
    fragmentShader: /* glsl */ `
      varying float vKind, vFade;
      void main() {
        vec2 q = gl_PointCoord - 0.5; float d = length(q);
        if (d > 0.5) discard;
        float a;
        vec3 col;
        if (vKind > 0.5) {
          a = smoothstep(0.5, 0.42, d) * smoothstep(0.28, 0.44, d) * 0.55 + smoothstep(0.14, 0.0, length(q - vec2(-0.16, -0.16))) * 0.8;
          col = vec3(0.6, 0.95, 1.0);
        } else {
          a = smoothstep(0.5, 0.0, d) * 0.6;
          col = vec3(0.35, 0.95, 0.9);
        }
        gl_FragColor = vec4(col * a * vFade, 1.0);
      }`,
    transparent: true, depthWrite: false, blending: THREE.AdditiveBlending,
  }))

  group.add(wall, floor, motes)
  const swimmers = createSwimmers(fish)
  group.add(swimmers.group)

  return {
    group,
    update(sec, dt) {
      time.value = sec
      swimmers.update(dt)
    },
  }
}

/** Dim neon fish crossing far behind the jar, each at its own depth, height and pace. */
function createSwimmers(ids) {
  const group = new THREE.Group()
  if (!ids.length) return { group, update() {} }
  const loader = new THREE.TextureLoader()
  const textures = new Map()
  const texture = (id) => {
    if (!textures.has(id)) {
      const t = loader.load(`./img/fish/${id}.png`)
      t.colorSpace = THREE.SRGBColorSpace
      textures.set(id, t)
    }
    return textures.get(id)
  }
  const plane = new THREE.PlaneGeometry(1.5, 1)
  const fish = []
  for (let i = 0; i < 3; i++) {
    const mesh = new THREE.Mesh(plane, new THREE.MeshBasicMaterial({
      transparent: true, blending: THREE.AdditiveBlending, depthWrite: false, toneMapped: false,
      side: THREE.DoubleSide, color: 0x9fe8ff,
    }))
    const f = { mesh, id: '', x: 0, y: 0, z: 0, dir: 1, speed: 0, phase: Math.random() * 6.28, t: 0 }
    fish.push(f)
    respawn(f, true)
    group.add(mesh)
  }

  function respawn(f, anywhere) {
    // A kind not already swimming, when there are enough kinds.
    const busy = new Set(fish.filter((o) => o !== f).map((o) => o.id))
    const pool = ids.filter((id) => !busy.has(id))
    f.id = (pool.length ? pool : ids)[Math.floor(Math.random() * (pool.length || ids.length))]
    f.mesh.material.map = texture(f.id)
    f.mesh.material.needsUpdate = true
    f.z = -2.8 - Math.random() * 3.2
    const far = (-f.z - 2.8) / 3.2 // 0 nearest .. 1 furthest
    f.dir = Math.random() < 0.5 ? -1 : 1
    f.span = 3 + -f.z * 0.6
    f.x = anywhere ? (Math.random() - 0.5) * f.span * 1.6 : -f.dir * f.span
    f.y = 1.2 + Math.random() * 3.6
    f.speed = 0.18 + Math.random() * 0.2
    f.mesh.material.opacity = 0.42 - far * 0.22
    const s = 0.55 + Math.random() * 0.35
    f.mesh.scale.set(f.dir * s, s, s)
  }

  return {
    group,
    update(dt) {
      fish.forEach((f) => {
        f.t += dt
        f.x += f.dir * f.speed * dt
        if (Math.abs(f.x) > f.span + 0.5) respawn(f, false)
        f.mesh.position.set(f.x, f.y + Math.sin(f.t * 0.8 + f.phase) * 0.12, f.z)
        f.mesh.rotation.z = Math.cos(f.t * 0.8 + f.phase) * 0.06 * f.dir
      })
    },
  }
}
