// Wires the pieces together: tilt → physics → 3D, poured food → Bluetooth, jar tap → connect,
// and the fish archive page on top.

import * as THREE from 'three'
import { createJarShape } from './physics/jar-shape.js'
import { FoodSim } from './physics/food-sim.js'
import { TiltInput } from './input/tilt.js'
import { AquariumLink, landingAngle } from './link/aquarium-link.js'
import { createCoords } from './render/coords.js'
import { createStage } from './render/stage.js'
import { createJarModel } from './render/jar-model.js'
import { createFoodModel } from './render/food-model.js'
import { createLabel } from './render/label.js'
import { createBackdrop } from './render/backdrop.js'
import { createDiagnostics } from './ui/diagnostics.js'
import { createArchive, cachedResidentIds } from './ui/archive.js'

const TAP_SLOP_PX = 12
const STEP_MS = 1000 / 60

const canvas = document.getElementById('c')
const tilt = new TiltInput()
const diagnostics = createDiagnostics(document.getElementById('diag'), { sensorAlive: () => tilt.sensorAlive() })
const link = new AquariumLink()
const shape = createJarShape()
const sim = new FoodSim(shape, { onPour: () => link.addFood(1, landingAngle(tilt.value)) })
const archive = createArchive(document.body, link)

let stage
try {
  stage = createStage(canvas, { width: 3.6, height: 4.7, focusY: 1.4 })
} catch (e) {
  diagnostics.fatal('这个浏览器打不开 3D（WebGL）：' + e.message)
  throw e
}
const coords = createCoords(shape)
const jar = createJarModel(coords)
const food = createFoodModel(coords)
const label = createLabel(coords)
// Fish swimming far behind the jar: your residents once the archive has been read.
const residents = cachedResidentIds()
const backdrop = createBackdrop({ fish: residents.length ? residents : ['clownfish', 'angelfish', 'tang'] })
jar.group.add(food.group, label.mesh)
stage.scene.add(jar.group, backdrop.group)

// ---------- Tapping the jar connects to the aquarium ----------
let press = null // { x, y } while a press started on the jar
let connect = () => link.connect()
canvas.addEventListener('pointerdown', (e) => {
  try { canvas.setPointerCapture(e.pointerId) } catch {}
  press = jar.hit(e.clientX, e.clientY, stage.camera) ? { x: e.clientX, y: e.clientY } : null
  TiltInput.requestPermission()
  keepScreenOn()
})
canvas.addEventListener('pointerup', (e) => {
  const tapped = press && Math.hypot(e.clientX - press.x, e.clientY - press.y) < TAP_SLOP_PX && jar.hit(e.clientX, e.clientY, stage.camera)
  press = null
  if (tapped && (link.state === 'idle' || link.state === 'err')) connect()
})
canvas.addEventListener('pointercancel', () => { press = null })

// ---------- Keep the screen on while feeding ----------
let wakeLock = null
async function keepScreenOn() {
  if (!('wakeLock' in navigator) || wakeLock) return
  try {
    wakeLock = await navigator.wakeLock.request('screen')
    wakeLock.addEventListener('release', () => { wakeLock = null })
  } catch {}
}
document.addEventListener('visibilitychange', () => { if (document.visibilityState === 'visible' && link.connected) keepScreenOn() })

// ---------- Frame loop: fixed 60 Hz physics, render at display rate ----------
let last = 0, backlog = 0, frame = 0
let paused = false
function loop(t) {
  requestAnimationFrame(loop)
  // The archive page covers everything: stop drawing the jar so the phone's GPU is free to
  // scroll the page (otherwise the page stutters and shows black tiles).
  if (archive.open !== paused) {
    paused = archive.open
    canvas.style.visibility = paused ? 'hidden' : ''
  }
  if (paused) { last = t; return }
  const dt = Math.min(t - (last || t), 100)
  backlog = Math.min(backlog + dt, 100)
  last = t
  while (backlog >= STEP_MS) {
    sim.step(tilt.update(), t)
    backlog -= STEP_MS
  }
  if (tilt.sensorAlive()) diagnostics.hide()
  link.setAngle(landingAngle(tilt.value))

  const sec = t / 1000
  jar.group.rotation.y = Math.sin(sec * 0.35) * 0.22 // a slow sway shows off the 3D
  jar.update(sim.lidOpen, sim.lidSide, sec)
  food.update(sim.particles)
  backdrop.update(sec, dt / 1000)
  if ((frame++ & 1) === 0) label.draw(link, !!press, t) // label animations at ~30 fps
  stage.render()
}
requestAnimationFrame(loop)

// Test hooks, only with ?debug in the URL.
if (new URLSearchParams(location.search).has('debug')) {
  window.__jar = {
    sim, tilt, link, THREE, food, coords, archive,
    stubConnect(fn) { connect = fn },
    labelScreen: () => label.screenCenter(stage.camera),
    jarHit: (x, y) => jar.hit(x, y, stage.camera),
  }
}
