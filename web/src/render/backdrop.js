// Background: a scrolling neon grid wall and drifting dust.

import * as THREE from 'three'
import { NEON } from '../config.js'

export function createBackdrop() {
  const group = new THREE.Group()

  const grid = new THREE.Mesh(new THREE.PlaneGeometry(26, 15), new THREE.ShaderMaterial({
    uniforms: { uTime: { value: 0 } },
    vertexShader: /* glsl */ `varying vec2 vUv; void main() { vUv = uv; gl_Position = projectionMatrix * modelViewMatrix * vec4(position, 1.0); }`,
    fragmentShader: /* glsl */ `
      uniform float uTime; varying vec2 vUv;
      float line(float v, float w) { return smoothstep(0.5 - w, 0.5, abs(fract(v) - 0.5)); }
      void main() {
        vec2 g = vUv * vec2(24.0, 14.0);
        float l = max(line(g.x, 0.03), line(g.y + uTime * 0.15, 0.03));
        vec3 col = mix(vec3(1.0, 0.17, 0.84), vec3(0.25, 0.96, 1.0), vUv.y);
        float fade = smoothstep(0.0, 0.35, vUv.y) * (1.0 - smoothstep(0.65, 1.0, vUv.y));
        fade *= 1.0 - smoothstep(0.2, 0.75, abs(vUv.x - 0.5));
        float scan = smoothstep(0.02, 0.0, abs(fract(vUv.y - uTime * 0.08) - 0.5));
        gl_FragColor = vec4(col * (l * 0.13 + scan * 0.12) * fade, 1.0);
      }`,
    depthWrite: false, blending: THREE.AdditiveBlending, transparent: true,
  }))
  grid.position.set(0, 1.6, -6)

  const n = 220, pos = new Float32Array(n * 3), col = new Float32Array(n * 3)
  const cyan = new THREE.Color(NEON.cyan), magenta = new THREE.Color(NEON.magenta)
  for (let i = 0; i < n; i++) {
    pos.set([(Math.random() - 0.5) * 12, Math.random() * 7 - 1.5, -Math.random() * 6 - 0.5], i * 3)
    const c = Math.random() < 0.6 ? cyan : magenta
    col.set([c.r, c.g, c.b], i * 3)
  }
  const geo = new THREE.BufferGeometry()
  geo.setAttribute('position', new THREE.BufferAttribute(pos, 3))
  geo.setAttribute('color', new THREE.BufferAttribute(col, 3))
  const dust = new THREE.Points(geo, new THREE.PointsMaterial({
    size: 0.035, vertexColors: true, transparent: true, opacity: 0.8, blending: THREE.AdditiveBlending, depthWrite: false,
  }))

  group.add(grid, dust)
  return {
    group,
    update(sec) {
      grid.material.uniforms.uTime.value = sec
      dust.rotation.y = Math.sin(sec * 0.05) * 0.3
      dust.position.y = (sec * 0.05) % 1
    },
  }
}
