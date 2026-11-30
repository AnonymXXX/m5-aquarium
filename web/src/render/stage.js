// Renderer, camera, lights and the bloom pass. Knows nothing about the jar itself.

import * as THREE from 'three'
import { RoomEnvironment } from '../../vendor/three/addons/environments/RoomEnvironment.js'
import { EffectComposer } from '../../vendor/three/addons/postprocessing/EffectComposer.js'
import { RenderPass } from '../../vendor/three/addons/postprocessing/RenderPass.js'
import { UnrealBloomPass } from '../../vendor/three/addons/postprocessing/UnrealBloomPass.js'
import { OutputPass } from '../../vendor/three/addons/postprocessing/OutputPass.js'

/**
 * @param {HTMLCanvasElement} canvas
 * @param {{ width: number, height: number, focusY: number }} subject  size of what must fit on screen
 */
export function createStage(canvas, subject) {
  const renderer = new THREE.WebGLRenderer({ canvas, antialias: true, powerPreference: 'high-performance' })
  renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2))
  renderer.toneMapping = THREE.ACESFilmicToneMapping
  renderer.toneMappingExposure = 0.95
  renderer.outputColorSpace = THREE.SRGBColorSpace

  const scene = new THREE.Scene()
  scene.background = new THREE.Color(0x02030a)
  scene.environment = new THREE.PMREMGenerator(renderer).fromScene(new RoomEnvironment(), 0.04).texture
  scene.environmentIntensity = 0.3

  scene.add(new THREE.AmbientLight(0x404a66, 0.6))
  const key = new THREE.DirectionalLight(0xffffff, 1.1)
  key.position.set(3, 5, 6)
  const rimMagenta = new THREE.DirectionalLight(0xff3be0, 1.0)
  rimMagenta.position.set(-4, 2, -5)
  const rimCyan = new THREE.DirectionalLight(0x3ff6ff, 0.9)
  rimCyan.position.set(5, 0.5, -2)
  scene.add(key, rimMagenta, rimCyan)

  const camera = new THREE.PerspectiveCamera(32, 1, 0.1, 100)
  const composer = new EffectComposer(renderer)
  composer.addPass(new RenderPass(scene, camera))
  const bloom = new UnrealBloomPass(new THREE.Vector2(256, 256), 0.55, 0.35, 0.88)
  composer.addPass(bloom)
  composer.addPass(new OutputPass())

  function resize() {
    const w = window.innerWidth, h = window.innerHeight
    renderer.setSize(w, h, false)
    composer.setSize(w, h)
    bloom.resolution.set(w / 2, h / 2)
    camera.aspect = w / h
    // Back off until the subject fits both vertically and horizontally.
    const t = Math.tan(THREE.MathUtils.degToRad(camera.fov / 2))
    const d = Math.max(subject.height / (2 * t), subject.width / (2 * t * camera.aspect))
    camera.position.set(0, subject.focusY + d * 0.18, d)
    camera.lookAt(0, subject.focusY - 0.05, 0)
    camera.updateProjectionMatrix()
  }
  window.addEventListener('resize', resize)
  resize()

  return { renderer, scene, camera, render: () => composer.render() }
}
