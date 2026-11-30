// The "鱼食" label wrapped around the jar. Its lower line shows the aquarium link status,
// and tapping it is how the user connects: the label is the only UI on the page.

import * as THREE from 'three'
import { NEON } from '../config.js'
import { clamp } from '../math.js'

const TEX_W = 1024, TEX_H = 440
const ARC = 1.3 // radians of the bottle the label wraps around
const STATE_COLOR = { idle: '#ffd84a', busy: '#5ff3ff', on: '#5ff3ff', retry: '#ff9a3c', err: '#ff5a5a' }

/** @param {ReturnType<import('./coords.js').createCoords>} c */
export function createLabel(c) {
  const canvas = document.createElement('canvas')
  canvas.width = TEX_W
  canvas.height = TEX_H
  const g = canvas.getContext('2d')
  const texture = new THREE.CanvasTexture(canvas)
  texture.colorSpace = THREE.SRGBColorSpace
  texture.anisotropy = 4

  const radius = c.bodyR + 0.012
  const height = (ARC * radius * TEX_H) / TEX_W
  const mesh = new THREE.Mesh(
    new THREE.CylinderGeometry(radius, radius, height, 48, 1, true, -ARC / 2, ARC),
    new THREE.MeshBasicMaterial({ map: texture, transparent: true, toneMapped: false, depthWrite: false }),
  )
  mesh.position.y = 0.62
  mesh.renderOrder = 6

  const raycaster = new THREE.Raycaster(), ndc = new THREE.Vector2()

  return {
    mesh,
    /** Screen-space hit test. */
    hit(clientX, clientY, camera) {
      ndc.set((clientX / window.innerWidth) * 2 - 1, -(clientY / window.innerHeight) * 2 + 1)
      raycaster.setFromCamera(ndc, camera)
      return raycaster.intersectObject(mesh, false).length > 0
    },
    /** Where the label's centre is on screen (for tests). */
    screenCenter(camera) {
      const v = new THREE.Vector3(0, 0, radius).applyMatrix4(mesh.matrixWorld).project(camera)
      return { x: ((v.x + 1) / 2) * window.innerWidth, y: ((1 - v.y) / 2) * window.innerHeight }
    },
    /**
     * @param {{ state: string, text: string, lastAckAt: number }} link
     * @param {boolean} pressed
     * @param {number} now ms
     */
    draw(link, pressed, now) {
      drawLabel(g, link, pressed, now)
      texture.needsUpdate = true
    },
  }
}

function drawLabel(g, link, pressed, now) {
  const W = TEX_W, H = TEX_H, pad = 26
  const state = link.state, color = STATE_COLOR[state]
  // Not connected yet: breathe, to hint that it can be tapped.
  const breathe = state === 'idle' ? 0.5 + 0.5 * (0.5 + 0.5 * Math.sin(now / 520)) : 1
  g.clearRect(0, 0, W, H)

  // Panel + neon frame
  roundRect(g, pad, pad, W - pad * 2, H - pad * 2, 46)
  const bg = g.createLinearGradient(0, 0, W, 0)
  bg.addColorStop(0, 'rgba(3,5,14,0.82)')
  bg.addColorStop(0.5, pressed ? 'rgba(48,40,14,0.9)' : 'rgba(12,16,32,0.68)')
  bg.addColorStop(1, 'rgba(3,5,14,0.82)')
  g.fillStyle = bg
  g.fill()
  glowStroke(g, NEON.label, [[22 + pressed * 8, 30, 0.35 * breathe], [7 + pressed * 3, 14, breathe]])

  cornerBrackets(g, W, H, pad + 22)
  g.save()
  g.font = '600 30px ui-monospace, Menlo, monospace'
  g.fillStyle = 'rgba(95,243,255,0.75)'
  g.textAlign = 'right'
  g.textBaseline = 'top'
  g.fillText('FEED·01', W - pad - 56, pad + 40)
  g.restore()

  // Title with a little fish
  const ty = H * 0.4
  g.save()
  g.fillStyle = '#ffe36a'
  g.strokeStyle = '#ffe36a'
  g.shadowColor = NEON.label
  g.shadowBlur = 18
  g.font = `700 ${Math.round(H * 0.28)}px -apple-system, "PingFang SC", sans-serif`
  g.textAlign = 'center'
  g.textBaseline = 'middle'
  g.fillText('鱼 食', W / 2 + 50, ty)
  fishIcon(g, W * 0.27, ty, H * 0.07)
  g.restore()

  // Divider
  const div = g.createLinearGradient(W * 0.12, 0, W * 0.88, 0)
  div.addColorStop(0, 'rgba(255,216,74,0)')
  div.addColorStop(0.5, 'rgba(255,216,74,0.55)')
  div.addColorStop(1, 'rgba(255,216,74,0)')
  g.strokeStyle = div
  g.lineWidth = 3
  g.beginPath()
  g.moveTo(W * 0.12, H * 0.62)
  g.lineTo(W * 0.88, H * 0.62)
  g.stroke()

  // Status light + text
  const fs = Math.round(H * 0.13)
  g.save()
  g.font = `600 ${fs}px -apple-system, "PingFang SC", sans-serif`
  g.textBaseline = 'middle'
  const dots = state === 'busy' || state === 'retry' ? '.'.repeat(1 + (((now / 400) | 0) % 3)) : ''
  const r = fs * 0.3, gap = fs * 0.55
  const x0 = W / 2 - (g.measureText(link.text + '...').width + r * 2 + gap) / 2, y0 = H * 0.79
  statusLight(g, state, color, x0 + r, y0, r, breathe, now - link.lastAckAt, now)
  g.globalAlpha = state === 'idle' ? 0.55 + 0.45 * breathe : 1
  g.shadowColor = color
  g.shadowBlur = 10
  g.fillStyle = state === 'idle' ? '#ffe36a' : color
  g.fillText(link.text + dots, x0 + r * 2 + gap, y0)
  g.restore()
}

/** idle: hollow ring · busy: spinner · on: lamp that flashes on every write · retry: blinking · err: solid */
function statusLight(g, state, color, x, y, r, breathe, sinceAck, now) {
  g.save()
  g.shadowColor = color
  if (state === 'busy') {
    g.strokeStyle = color; g.lineWidth = 6; g.shadowBlur = 14
    g.beginPath(); g.arc(x, y, r * 1.15, now / 180, now / 180 + Math.PI * 1.4); g.stroke()
  } else if (state === 'idle') {
    g.strokeStyle = color; g.globalAlpha = breathe; g.lineWidth = 5
    g.beginPath(); g.arc(x, y, r, 0, Math.PI * 2); g.stroke()
  } else {
    let alpha = 1, blur = 16
    if (state === 'on') { const k = clamp(1 - sinceAck / 300, 0, 1); alpha = 0.6 + 0.4 * k; blur = 12 + 30 * k }
    if (state === 'retry') alpha = 0.35 + 0.65 * (((now / 350) | 0) % 2)
    g.globalAlpha = alpha; g.shadowBlur = blur; g.fillStyle = color
    g.beginPath(); g.arc(x, y, r, 0, Math.PI * 2); g.fill()
  }
  g.restore()
}

function glowStroke(g, color, layers) {
  g.save()
  g.strokeStyle = color
  g.shadowColor = color
  for (const [width, blur, alpha] of layers) {
    g.lineWidth = width; g.shadowBlur = blur; g.globalAlpha = alpha
    g.stroke()
  }
  g.restore()
}

function cornerBrackets(g, W, H, o) {
  const b = 60
  g.save()
  g.strokeStyle = '#5ff3ff'; g.lineWidth = 6; g.globalAlpha = 0.85; g.shadowColor = '#5ff3ff'; g.shadowBlur = 12
  for (const [x, y, sx, sy] of [[o, o, 1, 1], [W - o, o, -1, 1], [o, H - o, 1, -1], [W - o, H - o, -1, -1]]) {
    g.beginPath(); g.moveTo(x, y + sy * b); g.lineTo(x, y); g.lineTo(x + sx * b, y); g.stroke()
  }
  g.restore()
}

function fishIcon(g, x, y, r) {
  g.lineWidth = 6
  g.beginPath(); g.ellipse(x, y, r * 1.4, r * 0.85, 0, 0, Math.PI * 2); g.stroke()
  g.beginPath(); g.moveTo(x - r * 1.4, y); g.lineTo(x - r * 2.3, y - r * 0.75); g.lineTo(x - r * 2.3, y + r * 0.75); g.closePath(); g.stroke()
  g.beginPath(); g.arc(x + r * 0.65, y - r * 0.15, 5, 0, Math.PI * 2); g.fill()
}

function roundRect(g, x, y, w, h, r) {
  g.beginPath()
  g.moveTo(x + r, y)
  g.arcTo(x + w, y, x + w, y + h, r)
  g.arcTo(x + w, y + h, x, y + h, r)
  g.arcTo(x, y + h, x, y, r)
  g.arcTo(x, y, x + w, y, r)
  g.closePath()
}
