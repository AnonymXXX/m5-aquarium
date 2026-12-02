// Web Bluetooth link to the aquarium.
// Protocol: write 3 bytes [0x01, pieces poured since last write, landing angle as int8 (+ = right)].
// On connect it first writes the time, 7 bytes [0x02, UTC epoch seconds uint32 LE, UTC offset
// in minutes int16 LE], so the tank's clock (homes growing, residents' trips) is right.
// A write goes out every `flushMs` while food is queued, and once per `heartbeatMs` otherwise;
// failed heartbeats detect a dropped link faster than the OS does.
// The fish archive is a read characteristic (see archive.js); reads and writes take turns,
// since Android allows one GATT operation at a time.

import { BLE } from '../config.js'
import { parseArchive } from './archive.js'

/** @typedef {'idle' | 'busy' | 'on' | 'retry' | 'err'} LinkState */

export class AquariumLink {
  /** @param {(state: LinkState, text: string) => void} onStatus */
  constructor(onStatus = () => {}) {
    this.onStatus = onStatus
    this.device = null
    this.characteristic = null
    this.archiveChar = null
    this.gattChain = Promise.resolve()
    this.pending = 0
    this.angle = 0
    this.writing = false
    this.writeFails = 0
    this.lastSendAt = 0
    this.lastAckAt = 0 // last successful write, for the status light
    this.retryTimer = 0
    this.setStatus('idle', '轻点连接鱼缸')
    setInterval(() => this.flush(), BLE.flushMs)
  }

  get connected() { return !!this.characteristic }

  setStatus(state, text) {
    this.state = state
    this.text = text
    this.onStatus(state, text)
  }

  /** Queue poured pieces; `angle` decides where they land in the tank. */
  addFood(count, angle) {
    if (!this.connected) return
    this.pending += count
    this.angle = angle
  }

  setAngle(angle) { this.angle = angle }

  /** Must be called from a user gesture (the browser shows a device chooser). */
  async connect() {
    if (!navigator.bluetooth) { this.setStatus('err', '请用安卓 Chrome 打开'); return }
    try {
      if (!this.device) {
        this.device = await navigator.bluetooth.requestDevice({
          filters: [{ name: BLE.deviceName }, { services: [BLE.service] }],
          optionalServices: [BLE.service],
        })
        this.device.addEventListener('gattserverdisconnected', () => this.lost('断开了，重连中'))
      }
      await this.open()
    } catch (e) {
      if (e?.name === 'NotFoundError' && !this.characteristic) {
        this.device = null // user closed the chooser
        this.setStatus('idle', '轻点连接鱼缸')
      } else {
        this.setStatus('retry', '连接失败，重试中')
        this.retryLater(3000)
      }
    }
  }

  async open() {
    clearTimeout(this.retryTimer)
    this.setStatus('busy', '连接中')
    const server = await this.device.gatt.connect()
    const service = await server.getPrimaryService(BLE.service)
    const characteristic = await service.getCharacteristic(BLE.characteristic)
    this.archiveChar = await service.getCharacteristic(BLE.archive).catch(() => null) // older firmware: none
    await characteristic.writeValueWithResponse(timePacket()) // before flush() can write
    this.characteristic = characteristic
    this.writeFails = 0
    this.lastAckAt = performance.now()
    this.setStatus('on', '已连上鱼缸')
  }

  /** The aquarium rebooted or went out of range: reconnect without asking the user again. */
  lost(text) {
    if (!this.device) return
    this.characteristic = null
    this.archiveChar = null
    this.writing = false
    this.writeFails = 0
    this.setStatus('retry', text)
    this.retryLater(1500)
  }

  retryLater(ms) {
    clearTimeout(this.retryTimer)
    this.retryTimer = setTimeout(async () => {
      try {
        if (this.device.gatt.connected) this.device.gatt.disconnect()
        await this.open()
      } catch {
        this.setStatus('retry', '找不到鱼缸，重连中')
        this.retryLater(3000)
      }
    }, ms)
  }

  /**
   * Runs one GATT operation after the ones already queued.
   * @template T @param {() => Promise<T>} fn @returns {Promise<T>}
   */
  gatt(fn) {
    const p = this.gattChain.then(fn)
    this.gattChain = p.catch(() => {})
    return p
  }

  /**
   * Reads the fish archive (archive.js). Null when not connected, when the read failed, or when
   * the tank's firmware has no archive yet (then `archiveMissing` is true).
   */
  async readArchive() {
    if (!this.characteristic) return null
    this.archiveMissing = !this.archiveChar
    if (!this.archiveChar) return null
    try {
      return parseArchive(await this.gatt(() => this.archiveChar.readValue()))
    } catch {
      return null
    }
  }

  async flush() {
    if (!this.characteristic || this.writing) return
    const now = performance.now()
    if (this.pending <= 0 && now - this.lastSendAt < BLE.heartbeatMs) return
    const n = Math.min(this.pending, 255)
    this.writing = true
    this.pending -= n
    this.lastSendAt = now
    try {
      const packet = new Uint8Array([1, n, this.angle & 0xff])
      await this.gatt(() => this.characteristic.writeValueWithResponse(packet))
      this.writeFails = 0
      this.lastAckAt = performance.now()
    } catch {
      this.pending += n
      if (++this.writeFails >= BLE.maxWriteFails) this.lost('没回应，重连中')
    }
    this.writing = false
  }
}

/** The phone's clock for the tank: [0x02, epoch seconds uint32 LE, UTC offset minutes int16 LE]. */
export function timePacket(date = new Date()) {
  const v = new DataView(new ArrayBuffer(7))
  v.setUint8(0, 2)
  v.setUint32(1, Math.floor(date.getTime() / 1000), true)
  v.setInt16(5, -date.getTimezoneOffset(), true)
  return new Uint8Array(v.buffer)
}

/**
 * Where poured food lands: the tank puts it at centre + sin(angle) × 110 px.
 * Grows with the phone's tilt and never swings back as the jar keeps turning.
 */
export function landingAngle(tiltDeg) {
  const t = Math.max(-1, Math.min(1, tiltDeg / 90))
  return Math.round((Math.asin(t * 0.55) * 180) / Math.PI)
}
