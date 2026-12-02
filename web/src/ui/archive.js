// "鱼的档案": a page over the food jar that shows who lives on the reef, how long they have been
// there, their families, the regulars still visiting and the rare moments seen so far.
// The data comes from the tank over Bluetooth (link.readArchive); the last copy is kept on the
// phone so the page still opens when the tank is out of reach. Names given to the fish are only
// stored on this phone.

import { BLE } from '../config.js'
import { HOME_KINDS, parseArchive } from '../link/archive.js'

// A little neon line fish like the tank's, tail swishing, with two bubbles rising.
const FISH_ICON = `<svg class="arc-icon" viewBox="0 0 34 24" aria-hidden="true">
  <g class="arc-tail"><path d="M9 12 L2.5 6.5 L4.5 12 L2.5 17.5 Z"/></g>
  <path d="M9 12 C12 5.5 21 4.5 26.5 9.2 C28 10.5 28 13.5 26.5 14.8 C21 19.5 12 18.5 9 12 Z"/>
  <path class="arc-fin" d="M15 7.2 L18 3.5 L21 6.4"/>
  <path class="arc-stripe" d="M17 6.4 C16 9.5 16 14.5 17 17.6"/>
  <circle class="arc-eye" cx="23.3" cy="10.6" r="1.3"/>
  <circle class="arc-bub b1" cx="31" cy="7" r="1.3"/><circle class="arc-bub b2" cx="32" cy="3" r="0.9"/>
</svg>`

const NAMES_KEY = 'fish-names'
const CACHE_KEY = 'fish-archive'

/** @param {HTMLElement} root  @param {import('../link/aquarium-link.js').AquariumLink} link */
export function createArchive(root, link) {
  const button = h('button', { class: 'arc-open', type: 'button', 'aria-label': '鱼的档案' })
  button.innerHTML = FISH_ICON + '<span>鱼的档案</span>' // static markup, no user text
  const panel = h('section', { class: 'arc', hidden: '' })
  root.append(button, panel)

  let open = false, timer = 0, data = loadCache(), reading = false
  let shown = ''      // text of what is on the page now: rebuild only when it would change
  let touchedAt = -1e9 // last scroll / touch: never rebuild under a moving finger or a fling
  const names = loadNames()
  for (const ev of ['scroll', 'touchstart', 'touchmove', 'wheel'])
    panel.addEventListener(ev, () => { touchedAt = performance.now() }, { passive: true })

  button.addEventListener('click', () => show())
  panel.addEventListener('click', (e) => {
    const t = /** @type {HTMLElement} */ (e.target)
    if (t.closest('.arc-close')) hide()
    else if (t.closest('.arc-connect')) link.connect()
  })

  function show() {
    open = true
    panel.hidden = false
    button.hidden = true
    render(true)
    refresh()
    timer = setInterval(refresh, BLE.archiveMs)
  }
  function hide() {
    open = false
    panel.hidden = true
    button.hidden = false
    clearInterval(timer)
  }

  async function refresh() {
    if (!open || reading || !link.connected) { if (open) render(); return }
    reading = true
    const a = await link.readArchive()
    reading = false
    if (a) {
      data = { a, readAt: Date.now() }
      saveCache(a)
    }
    if (open) render()
  }

  // Rebuilding the page while it scrolls stops the fling and reloads the pictures, so the page
  // is only rebuilt when its text changed, and not while it is being scrolled (the next refresh
  // catches up) or a name is being typed.
  function render(force = false) {
    if (panel.contains(document.activeElement) && document.activeElement.tagName === 'INPUT') return
    if (!force && performance.now() - touchedAt < 1500) return
    const nodes = view(data, link, names)
    const text = nodes.map((n) => n.textContent).join('\n') + JSON.stringify(names)
    if (!force && text === shown) return
    shown = text
    const scroll = panel.scrollTop
    panel.replaceChildren(...nodes)
    panel.scrollTop = scroll
  }

  return { get open() { return open } }
}

// ---------- the page ----------

function view(data, link, names) {
  const out = [h('header', { class: 'arc-head' },
    h('h1', {}, '鱼的档案'),
    h('button', { class: 'arc-close', type: 'button', 'aria-label': '关闭' }, '×'))]

  const live = link.connected && data && Date.now() - data.readAt < BLE.archiveMs * 3
  if (!link.connected) {
    out.push(h('div', { class: 'arc-note' },
      data ? `没连着鱼缸，下面是 ${clockText(data.readAt)} 的样子。` : '连上鱼缸才能看到鱼的档案。',
      link.state === 'idle' || link.state === 'err' ? h('button', { class: 'arc-connect', type: 'button' }, '连接鱼缸') : ` ${link.text}…`))
  } else if (link.archiveMissing) {
    out.push(h('div', { class: 'arc-note' }, '鱼缸的固件还没有档案功能，更新固件后再来看。'))
  } else if (!data) {
    out.push(h('div', { class: 'arc-note' }, '正在读取…'))
  }
  if (!data) return out

  const { a, readAt } = data
  // Reef seconds -> phone time. While offline the reef keeps going, so ages count on from the read.
  const lag = live ? 0 : Math.max(0, (Date.now() - readAt) / 1000)
  const now = a.now + lag
  const toMs = (t) => Date.now() + (t - now) * 1000
  const tank = a.species.filter((s) => s.wants) // the big animals only pass by far away
  const residents = tank.filter((s) => s.home >= 0)
  const regulars = tank.filter((s) => s.home < 0 && s.visits > 0).sort((x, y) => y.visits - x.visits)
  const unseen = tank.filter((s) => s.home < 0 && s.visits === 0)
  const kids = tank.reduce((n, s) => n + s.kids, 0)

  out.push(h('p', { class: 'arc-sum' },
    `礁石第 ${Math.floor((now - a.born) / 86400) + 1} 天 · ${residents.length} 位住户`,
    live ? ` · 缸里现在 ${tank.filter((s) => s.inTank).length} 种鱼` : '',
    kids ? ` · ${kids} 条小鱼已长大离巢` : ''))

  out.push(h('h2', {}, '住户'))
  for (const s of residents) out.push(residentCard(s, a, now, toMs, live, names))

  if (regulars.length) {
    out.push(h('h2', {}, '常来的客人'))
    for (const s of regulars) out.push(visitorCard(s, a, live, names))
  }
  if (unseen.length) {
    out.push(h('h2', {}, '还没来过'))
    out.push(h('div', { class: 'arc-grid' }, ...unseen.map((s) =>
      h('div', { class: 'arc-mini' }, portrait(s, true), h('span', {}, '？？？')))))
  }

  out.push(h('h2', {}, `奇遇册 ${a.moments.filter((m) => m.seen).length}/${a.moments.length}`))
  for (const m of a.moments) {
    out.push(h('div', { class: 'arc-moment' + (m.seen ? '' : ' dim') },
      h('span', { class: 'arc-star' }, m.seen ? '★' : '☆'),
      h('div', {},
        h('b', {}, m.seen ? m.name : '？？？'),
        h('p', {}, m.seen ? m.text : `提示：${m.hint}`),
        m.seen && m.at ? h('small', {}, `第一次看到：${dateText(toMs(m.at))}`) : '')))
  }
  out.push(h('p', { class: 'arc-foot' }, '名字只存在这台手机上。'))
  return out
}

function residentCard(s, a, now, toMs, live, names) {
  const home = a.homes[s.home]
  const lines = [`住在${HOME_KINDS[home?.kind] ?? '礁石'}，住了 ${duration(now - s.since)}`]
  if (s.size > 1.01) lines.push(`吃得好，长大了 ${Math.round((s.size - 1) * 100)}%`)
  if (live) lines.push(s.away ? `出门逛去了，${clockText(toMs(s.until))} 前后回来` : s.inTank ? '正在缸里' : '在家附近')
  else if (s.away) lines.push('出门逛去了')

  const fam = []
  if (home?.mate) {
    fam.push(`有了伴侣，一起住了 ${duration(now - home.mateSince)}`)
    if (home.eggs) fam.push(`${home.eggs} 颗卵，${clockText(toMs(home.eggsAt + a.hatchS))} 前后孵出来`)
    if (home.fry) {
      const age = Math.min(1, (now - home.fryBorn) / a.growS)
      fam.push(`${home.fry} 条小鱼跟着游，长到了 ${Math.round(age * 100)}%`)
    }
  } else {
    fam.push('还单着，住久了可能会有同类来找它')
  }
  if (s.kids) fam.push(`已经有 ${s.kids} 条小鱼长大离家，偶尔会回来看看`)

  return h('article', { class: 'arc-card' },
    portrait(s),
    h('div', { class: 'arc-body' },
      nameField(s, names),
      kindLine(s, names),
      ...lines.map((t) => h('p', {}, t)),
      h('div', { class: 'arc-fam' }, ...fam.map((t) => h('p', {}, t)))))
}

function visitorCard(s, a, live, names) {
  return h('article', { class: 'arc-card guest' },
    portrait(s),
    h('div', { class: 'arc-body' },
      nameField(s, names),
      kindLine(s, names),
      h('p', {}, `来过 ${s.visits} 次，吃过 ${s.bites} 口鱼食${live && s.inTank ? '，正在缸里' : ''}`),
      h('p', { class: 'arc-hint' }, settleHint(s, a))))
}

/** What still keeps a visitor from moving in. */
function settleHint(s, a) {
  const visits = Math.max(0, a.settleVisits - s.visits), bites = Math.max(0, a.settleBites - s.bites)
  const kind = HOME_KINDS[s.wants]
  if (visits || bites) {
    const need = [visits && `再来 ${visits} 次`, bites && `再吃 ${bites} 口`].filter(Boolean).join('、')
    return `${need}，就可能住下来`
  }
  const homes = a.homes.filter((x) => x.kind === s.wants)
  const free = homes.filter((x) => !a.species.some((o) => o.home === x.index))
  if (!free.length) return `想住${kind}，可惜已经有住户了`
  if (free.some((x) => x.growth >= 1)) return `很喜欢这里，哪天该走的时候可能就不走了`
  if (free.some((x) => x.growth > 0)) return `想住${kind}，${kind}正在长`
  const day = Math.min(...free.map((x) => x.unlockDay))
  return free.length < homes.length
    ? `${kind}已经有住户了，新的一丛礁石第 ${day + 1} 天才长出来`
    : `想住${kind}，礁石第 ${day + 1} 天才长出来`
}

/** The species under a given name; without one, a hint that the name can be changed. */
function kindLine(s, names) {
  return names[s.id] ? h('div', { class: 'arc-kind' }, s.name) : h('div', { class: 'arc-kind tip' }, '轻点名字，给它起个名')
}

function nameField(s, names) {
  const input = h('input', { class: 'arc-name', maxlength: '10', enterkeyhint: 'done', 'aria-label': `给${s.name}起名` })
  input.value = names[s.id] ?? ''
  input.placeholder = s.name
  const save = () => {
    const v = input.value.trim()
    if (v) names[s.id] = v; else delete names[s.id]
    localStorage.setItem(NAMES_KEY, JSON.stringify(names))
  }
  input.addEventListener('change', save)
  input.addEventListener('keydown', (e) => { if (e.key === 'Enter') input.blur() })
  return input
}

function portrait(s, hidden = false) {
  return h('img', { class: 'arc-pic' + (hidden ? ' unseen' : ''), src: `./img/fish/${s.id}.png`, alt: hidden ? '' : s.name })
}

// ---------- storage ----------

/** Species living on the reef as of the last read (for the fish swimming in the background). */
export function cachedResidentIds() {
  return loadCache()?.a.species.filter((s) => s.home >= 0 && s.wants).map((s) => s.id) ?? []
}

function loadNames() {
  try { return JSON.parse(localStorage.getItem(NAMES_KEY)) || {} } catch { return {} }
}

function loadCache() {
  try {
    const c = JSON.parse(localStorage.getItem(CACHE_KEY))
    const a = c && parseArchive(new DataView(Uint8Array.from(atob(c.bytes), (ch) => ch.charCodeAt(0)).buffer))
    return a ? { a, readAt: c.readAt } : null
  } catch { return null }
}

/** Keeps the raw bytes, so the cache goes through the same parser as a fresh read. */
function saveCache(a) {
  try {
    localStorage.setItem(CACHE_KEY, JSON.stringify({ bytes: btoa(String.fromCharCode(...a.bytes)), readAt: Date.now() }))
  } catch {}
}

// ---------- text ----------

function duration(sec) {
  sec = Math.max(0, sec)
  if (sec < 3600) return `${Math.max(1, Math.round(sec / 60))} 分钟`
  if (sec < 86400) return `${Math.round(sec / 3600)} 小时`
  const d = Math.floor(sec / 86400), hr = Math.round((sec % 86400) / 3600)
  return d < 3 && hr ? `${d} 天 ${hr} 小时` : `${d} 天`
}

function clockText(ms) {
  const d = new Date(ms), today = new Date()
  const hm = `${d.getHours()}:${String(d.getMinutes()).padStart(2, '0')}`
  const days = Math.round((new Date(d).setHours(0, 0, 0, 0) - today.setHours(0, 0, 0, 0)) / 86400000)
  return days === 0 ? hm : days === 1 ? `明天 ${hm}` : days === -1 ? `昨天 ${hm}` : `${d.getMonth() + 1}月${d.getDate()}日 ${hm}`
}

function dateText(ms) {
  const d = new Date(ms)
  return `${d.getMonth() + 1}月${d.getDate()}日 ${d.getHours()}:${String(d.getMinutes()).padStart(2, '0')}`
}

/** Tiny element builder: attributes, then children (strings or nodes; '' is skipped). */
function h(tag, attrs, ...children) {
  const el = document.createElement(tag)
  for (const [k, v] of Object.entries(attrs)) el.setAttribute(k, v)
  for (const c of children) if (c !== '' && c != null) el.append(c)
  return el
}
