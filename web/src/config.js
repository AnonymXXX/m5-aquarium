// All tunable values in one place.

/** Bluetooth contract with the aquarium firmware (see firmware `src/ble_link.cpp`). */
export const BLE = {
  deviceName: 'Aquarium-S3',
  service: 'a9a10001-7c3e-4f1a-9b8e-6d2f0c0a5e11',
  characteristic: 'a9a10002-7c3e-4f1a-9b8e-6d2f0c0a5e11',
  /** Read: the fish archive (firmware 2026-12 and later; older tanks don't have it). */
  archive: 'a9a10003-7c3e-4f1a-9b8e-6d2f0c0a5e11',
  /** How often the open archive page re-reads the tank. */
  archiveMs: 3000,
  /** How often queued food is flushed to the aquarium. */
  flushMs: 100,
  /** Heartbeat interval when nothing is being poured. */
  heartbeatMs: 1000,
  /** Consecutive failed writes before the link is treated as lost. */
  maxWriteFails: 2,
}

export const JAR = {
  /** Pieces of food in a full jar (fills the body to about 2/3). */
  capacity: 100,
  /** The jar turns this many times faster than the phone, so ~55° of phone tilt starts pouring. */
  tiltGain: 1.8,
  /** Lid starts opening past this tilt (degrees) and is fully open ~18° later. */
  lidOpenFrom: 10,
  /** Auto refill: jar upright (within this many degrees) and lid closed for `refillDelayFrames`. */
  refillUprightDeg: 15,
  refillDelayFrames: 60,
  /** Don't refill until this long after the last piece left the jar. */
  refillAfterPourMs: 1200,
  /** Pieces added per physics frame while refilling (60 frames/s). */
  refillRate: 0.5,
  /**
   * The neck lets food through a few pieces at a time, so a full jar takes ~8 s to empty.
   * Pieces per second grows from `pourMin` once the jar itself is past `pourFromDeg`
   * to `pourMax` when it is close to upside down.
   */
  pourFromDeg: 75,
  pourMin: 2.5,
  pourMax: 13,
}

/** Fish food colours per kind (render/food-model.js): sinking pellets, spirulina sticks, tropical flakes. */
export const FOOD_COLORS = {
  pellet: ['#e8612c', '#d9441f', '#f29a2e', '#b8532a', '#f2bf3a'],
  stick: ['#5f9e3c', '#7fae45', '#3f7f3a', '#a7743a'],
  flake: ['#e8392f', '#f5c33b', '#4cab4a', '#f07f26', '#e2557a', '#8fc64a'],
}

export const NEON = { cyan: 0x3ff6ff, magenta: 0xff2bd6, purple: 0xa04dff, label: '#ffd84a' }
