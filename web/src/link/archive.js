// The fish archive the aquarium serves over Bluetooth (read characteristic, layout in the
// firmware's src/ble_link.h). Turns the bytes into plain objects; times stay in reef seconds,
// with `now` the reef clock at the moment of the read.

/** Firmware species order (src/fish.cpp SPECIES). */
export const SPECIES = [
  { id: 'blue', name: '蓝鱼' },
  { id: 'angelfish', name: '神仙鱼' },
  { id: 'green', name: '斑马鱼' },
  { id: 'clownfish', name: '小丑鱼' },
  { id: 'puffer', name: '河豚' },
  { id: 'goldfish', name: '金鱼' },
  { id: 'angler', name: '鮟鱇' },
  { id: 'tetras', name: '灯鱼' },
  { id: 'tang', name: '刺尾鲷' },
  { id: 'shark', name: '鲨鱼' },
  { id: 'turtle', name: '海龟' },
  { id: 'manta', name: '蝠鲼' },
]

/** HomeKind in src/fish.h. */
export const HOME_KINDS = ['', '海葵', '水草', '珊瑚', '沙地', '礁石洞']

/** Moment in src/reef.h. */
export const MOMENTS = [
  { id: 'kiss', name: '碰碰嘴', text: '一对伴侣游到一起碰了碰嘴，冒出一颗小爱心。', hint: '有鱼成家以后，偶尔能看到' },
  { id: 'bubble', name: '吐泡泡', text: '一条闲着的鱼对着水面吐了一串泡泡。', hint: '白天鱼闲下来的时候' },
  { id: 'whale', name: '鲸鲨路过', text: '一条鲸鲨从很远的地方慢慢游了过去。', hint: '远处的大家伙里，很少才有一次' },
  { id: 'moon', name: '满月的光', text: '满月的夜里，月光照进了水面。', hint: '满月前后一天的晚上' },
]

/**
 * @param {DataView} v
 * @returns {object | null} null when the bytes are not an archive this page understands;
 *   `bytes` keeps a copy of the raw value
 */
export function parseArchive(v) {
  if (v.byteLength < 30 || v.getUint8(0) !== 0x03 || v.getUint8(1) !== 1) return null
  let o = 2
  const u8 = () => v.getUint8(o++)
  const i8 = () => v.getInt8(o++)
  const u16 = () => { const x = v.getUint16(o, true); o += 2; return x }
  const i16 = () => { const x = v.getInt16(o, true); o += 2; return x }
  const u32 = () => { const x = v.getUint32(o, true); o += 4; return x }

  const a = { bytes: new Uint8Array(v.buffer, v.byteOffset, v.byteLength).slice(), now: u32(), born: u32(), tzMin: i16(), clockReal: !!u8() }
  const speciesN = u8(), homesN = u8(), momentsN = u8()
  a.settleVisits = u8(); a.settleBites = u8()
  a.hatchS = u32(); a.growS = u32()
  const inView = u16(), seen = u16()
  if (v.byteLength < o + speciesN * 20 + homesN * 18 + momentsN * 4) return null

  a.species = []
  for (let i = 0; i < speciesN; i++) {
    const s = {
      index: i, ...(SPECIES[i] ?? { id: `sp${i}`, name: `鱼 ${i}` }),
      visits: u16(), bites: u16(), home: i8(), away: !!u8(), size: u16() / 1000,
      since: u32(), until: u32(), kids: u16(), wants: u8(), inTank: !!(inView & (1 << i)),
    }
    o++
    a.species.push(s)
  }
  a.homes = []
  for (let h = 0; h < homesN; h++) {
    const home = { index: h, kind: u8(), growth: u8() / 100, mate: !!u8(), eggs: u8(), fry: u8(), unlockDay: u8() }
    Object.assign(home, { mateSince: u32(), eggsAt: u32(), fryBorn: u32() })
    a.homes.push(home)
  }
  a.moments = []
  for (let m = 0; m < momentsN; m++) {
    const at = u32()
    a.moments.push({ ...(MOMENTS[m] ?? { id: `m${m}`, name: '？', text: '', hint: '' }), seen: !!(seen & (1 << m)), at })
  }
  return a
}
