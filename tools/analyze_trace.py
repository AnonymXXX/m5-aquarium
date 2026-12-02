#!/usr/bin/env python3
"""Reads a serial log with the behaviour trace on (serial "trace 1", format in src/trace.h)
and reports, per fish, what it did, then lists anything that looks wrong.

    python3 tools/analyze_trace.py serial.log
"""
import math
import re
import sys
from collections import defaultdict

W, SURFACE_Y, FLOOR_Y = 320, 46, 212
RES_ON_MAX = 3
STAY_S, TRIP_S = (600, 1500), (900, 3600)

# species: size, home kind (mirrors src/fish.cpp)
SPECIES = {
    'blue': (14, 'coral'), 'angelfish': (13, 'weed'), 'green': (9, 'weed'), 'clownfish': (11, 'anemone'),
    'puffer': (11, 'cave'), 'goldfish': (11, 'sand'), 'angler': (13, 'cave'), 'tetras': (5, 'weed'),
    'tang': (12, 'coral'), 'shark': (20, None), 'turtle': (17, None), 'manta': (18, None),
}
# home index: kind, x, unlock day (mirrors src/reef.cpp)
HOMES = [('anemone', 100, 0), ('weed', 31, 0), ('coral', 72, 1), ('sand', 186, 3), ('cave', 236, 5), ('weed', 300, 7)]


def half_box(sp):
    s = SPECIES[sp][0]
    if sp == 'tetras':
        return 22, 12
    return s * 1.3, s * 0.62


class Fish:
    def __init__(self, uid, sp):
        self.uid, self.sp = uid, sp
        self.samples = []  # (ms, role, home, state, x, y, vx, vy, face, chasing, mode)
        self.events = []   # (ms, event, detail)

    def ev(self, name):
        return [e for e in self.events if e[1] == name]


def parse(path):
    fish, reef, events, other = {}, [], [], []
    viewer, knocks = [], []  # (ms, near), (ms, x, y)
    for raw in open(path, errors='replace'):
        line = re.sub(r'^\s*[\d.]+\s+', '', raw.strip())  # drop serial_test.py timestamps
        p = line.split()
        if len(p) < 3:
            continue
        if p[0] == 'V' and len(p) >= 3:
            viewer.append((int(p[1]), int(p[2])))
        elif p[0] == 'K' and len(p) >= 4:
            knocks.append((int(p[1]), float(p[2]), float(p[3])))
        elif p[0] == 'T' and p[2] == 'R' and len(p) >= 10:
            reef.append(dict(ms=int(p[1]), epoch=int(p[3]), age=float(p[4]), res=int(p[5]), target=int(p[6]),
                             used=int(p[7]), vis=int(p[8]), food=int(p[9]),
                             night=float(p[10]) if len(p) > 10 else 0.0))
        elif p[0] == 'T' and p[2] == 'F' and len(p) >= 21:
            uid, sp = int(p[3]), p[4]
            f = fish.setdefault(uid, Fish(uid, sp))
            f.samples.append((int(p[1]), p[5], int(p[6]), int(p[7]), float(p[8]), float(p[9]), float(p[10]),
                              float(p[11]), float(p[14]), int(p[18]), int(p[19]),
                              int(p[21]) if len(p) > 21 else 0))  # [11] uid of the resident it follows
        elif p[0] == 'T' and p[2] == 'X' and len(p) >= 7:
            other.append((int(p[1]), p[3], int(p[4]), float(p[5]), float(p[6])))
        elif p[0] == 'E' and len(p) >= 5:
            uid = int(p[2])
            f = fish.setdefault(uid, Fish(uid, p[3]))
            e = (int(p[1]), p[4], int(p[5]) if len(p) > 5 else None)
            f.events.append(e)
            events.append((e[0], uid, p[3], e[1], e[2]))
    return fish, reef, events, other, viewer, knocks


def epoch_at(reef, ms):
    """Reef clock (s) at a millis() time, interpolated from the R lines."""
    if not reef:
        return None
    best = min(reef, key=lambda r: abs(r['ms'] - ms))
    nxt = [r for r in reef if r['ms'] > best['ms']][:1]
    if nxt:
        rate = (nxt[0]['epoch'] - best['epoch']) / max(1, nxt[0]['ms'] - best['ms'])
    else:
        rate = 0.001
    return best['epoch'] + (ms - best['ms']) * rate


def runs(samples, pred, min_s):
    """Spans (start ms, end ms) where pred holds on consecutive samples for at least min_s seconds."""
    out, start, last = [], None, None
    for s in samples:
        if pred(s):
            if start is None:
                start = s[0]
            last = s[0]
        else:
            if start is not None and (last - start) / 1000 >= min_s:
                out.append((start, last))
            start = None
    if start is not None and (last - start) / 1000 >= min_s:
        out.append((start, last))
    return out


def fmt_t(ms, t0):
    return f'{(ms - t0) / 1000:6.0f}s'


def main(path):
    fish, reef, events, other, viewer, knocks = parse(path)
    if not reef:
        sys.exit('no trace lines (turn it on with serial "trace 1")')
    t0 = reef[0]['ms']
    span = (reef[-1]['ms'] - t0) / 1000
    issues = []

    def issue(ms, what):
        issues.append((ms, what))

    end_ms = reef[-1]['ms']
    near_spans, on = [], None
    for ms, v in viewer:
        if v and on is None:
            on = ms
        elif not v and on is not None:
            near_spans.append((on, ms)); on = None
    if on is not None:
        near_spans.append((on, end_ms))
    # Hovering at the glass or by a knock is meant to look still.
    attend = near_spans + [(ms, ms + 10000) for ms, _, _ in knocks]

    def attending(a, b):
        return any(a < e and b > s for s, e in attend)

    night_ms = [r['ms'] for r in reef if r['night'] > 0.5]

    def at_night(a, b):  # asleep: lying still is the point
        return any(a <= m <= b for m in night_ms)

    print(f'# Trace {span / 60:.1f} min, reef clock {reef[0]["age"]:.2f}d -> {reef[-1]["age"]:.2f}d, '
          f'{len(fish)} fish individuals\n')

    # ---- per fish ----
    print('## Fish\n')
    print('| # | species | role | in view | bites | full | chases | settle | trips | near home | flips/min |')
    print('|---|---|---|---|---|---|---|---|---|---|---|')
    for uid in sorted(fish):
        f = fish[uid]
        sm = f.samples
        if not sm:
            continue
        size, kind = SPECIES.get(f.sp, (10, None))
        roles = ''.join(dict.fromkeys(s[1] for s in sm))
        view = (sm[-1][0] - sm[0][0]) / 1000
        bites = len(f.ev('eat'))
        settle = f.ev('settle')
        trips = f.ev('trip')

        # near home: residents in the tank (state 1) and not chasing food, within 70 px of their home's x
        res_in = [s for s in sm if s[1] == 'R' and s[3] == 1 and s[2] >= 0 and not s[9]]
        near = None
        if res_in:
            near = sum(abs(s[4] - HOMES[s[2]][1]) < 70 for s in res_in) / len(res_in)
        # turning: sign changes of face
        flips = sum(1 for a, b in zip(sm, sm[1:]) if (a[8] >= 0) != (b[8] >= 0))
        fpm = flips / max(view / 60, 0.1)
        print(f'| {uid} | {f.sp} | {roles} | {view:.0f}s | {bites} | {len(f.ev("full"))} | {len(f.ev("chase"))} | '
              f'{settle[0][2] if settle else ""} | {len(trips)} | {"" if near is None else f"{near:.0%}"} | {fpm:.1f} |')

        # ---- checks ----
        in_tank = [s for s in sm if s[3] == 1]
        # stuck: barely moving for 8 s+, not chasing (anglerfish lurk on purpose: 25 s)
        lim = 25 if f.sp == 'angler' else 8
        for a, b in runs(in_tank, lambda s: math.hypot(s[6], s[7]) < 0.05 and not s[9], lim):
            if attending(a, b) or at_night(a, b):
                continue
            issue(a, f'#{uid} {f.sp} barely moves for {(b - a) / 1000:.0f}s at x={[s for s in sm if s[0] == a][0][4]:.0f}')
        # pinned to a side wall
        for a, b in runs(in_tank, lambda s: s[4] < size + 10 or s[4] > W - size - 10, 6):
            issue(a, f'#{uid} {f.sp} stays against a side wall for {(b - a) / 1000:.0f}s')
        # pinned under the surface (turtle surfaces to breathe for a few seconds)
        lim = 8 if f.sp == 'turtle' else 6
        for a, b in runs(in_tank, lambda s: s[5] < SURFACE_Y + 10, lim):
            issue(a, f'#{uid} {f.sp} stays at the surface for {(b - a) / 1000:.0f}s')
        # slow to come in / go out
        for a, b in runs(sm, lambda s: s[3] == 0, 20):
            issue(a, f'#{uid} {f.sp} takes {(b - a) / 1000:.0f}s to swim in')
        for a, b in runs(sm, lambda s: s[3] == 2, 30):
            issue(a, f'#{uid} {f.sp} takes {(b - a) / 1000:.0f}s to swim out')
        # visitor overstaying (stays 45-100 s, longer only while food is falling)
        vis_in = [s for s in sm if s[1] == 'V' and s[3] == 1]
        if vis_in and (vis_in[-1][0] - vis_in[0][0]) / 1000 > 180:
            issue(vis_in[0][0], f'#{uid} {f.sp} visitor stays {(vis_in[-1][0] - vis_in[0][0]) / 1000:.0f}s')
        # resident far from home
        if near is not None and len(res_in) >= 60 and near < 0.25:
            issue(res_in[0][0], f'#{uid} {f.sp} resident near its home only {near:.0%} of the time')
        # chases that never end in a bite: continuous chasing spans with no "eat" inside
        eats = [e[0] for e in f.ev('eat')]
        for a, b in runs(sm, lambda s: s[9] == 1, 10):
            if not any(a <= t <= b + 1000 for t in eats):
                issue(a, f'#{uid} {f.sp} chased food for {(b - a) / 1000:.0f}s without a bite')
        # clownfish flit about the anemone, tetras wheel as a school and the danio darts and stops:
        # they turn a lot by design
        # turning around while hovering at the glass (the outline narrows, it must not flip)
        for a, b in near_spans:
            hov = [s for s in sm if a + 3000 <= s[0] <= b and s[3] == 1 and not s[9]]
            fl = sum(1 for x, y in zip(hov, hov[1:]) if (x[8] >= 0) != (y[8] >= 0) and abs(x[8]) < 0.7 and abs(y[8]) < 0.7)
            if fl >= 4:
                issue(a, f'#{uid} {f.sp} flips {fl} times while watching')
        if 'M' in roles or 'F' in roles:
            pass  # mates and young turn whenever their resident does
        elif fpm > (40 if f.sp in ('clownfish', 'tetras') else 30 if f.sp == 'green' else 20) and view > 30:
            issue(sm[0][0], f'#{uid} {f.sp} turns around {fpm:.0f} times a minute')
        # settling: right home kind, home already grown
        for ms, _, h in settle:
            hk, _, unlock = HOMES[h]
            age = min(reef, key=lambda r: abs(r['ms'] - ms))['age']
            if hk != kind:
                issue(ms, f'#{uid} {f.sp} settled in a {hk} home (wants {kind})')
            if age < unlock:
                issue(ms, f'#{uid} {f.sp} settled in home {h} before it grew (age {age:.2f}d < {unlock})')
        if kind is None:
            issue(sm[0][0], f'#{uid} {f.sp} is a big animal but swam into the tank (they only pass far away)')
        if kind is None and (settle or 'R' in roles):
            issue(sm[0][0], f'#{uid} {f.sp} is a big animal but became a resident')

    # ---- tank-wide ----
    # more residents than the cap: fine for a moment right after one settles, not for long
    for a, b in runs([(r['ms'], r['res']) for r in reef], lambda r: r[1] > RES_ON_MAX, 0):
        if (b - a) / 1000 >= 15:
            issue(a, f'{(b - a) / 1000:.0f}s with more than {RES_ON_MAX} residents in view')
    crowded = [r for r in reef if r['used'] > 6]
    if crowded:
        issue(crowded[0]['ms'], f'{len(crowded)}s with more than 6 slots in use')

    # same species twice, and overlaps, per sample time
    by_ms = defaultdict(list)
    for f in fish.values():
        for s in f.samples:
            by_ms[s[0]].append((f, s))
    dup_secs, overlap = 0, defaultdict(int)
    total = len(by_ms)
    for ms, row in by_ms.items():
        sps = [f.sp for f, s in row if s[1] in 'RV']  # a resident's mate, young and kin may share it
        if len(sps) != len(set(sps)):
            dup_secs += 1
        for i in range(len(row)):
            for j in range(i + 1, len(row)):
                (fa, a), (fb, b) = row[i], row[j]
                if a[9] or b[9] or a[3] != 1 or b[3] != 1 or a[1] in 'MF' or b[1] in 'MF':
                    continue
                ax, ay = half_box(fa.sp)
                bx, by = half_box(fb.sp)
                if abs(a[4] - b[4]) < (ax + bx) * 0.6 and abs(a[5] - b[5]) < (ay + by) * 0.6:
                    overlap[(fa.sp, fb.sp)] += 1
    if dup_secs:
        issue(t0, f'{dup_secs}s with two fish of the same species in view')
    for (a, b), n in sorted(overlap.items(), key=lambda kv: -kv[1]):
        if n >= 10:
            issue(t0, f'{a} and {b} overlap (not feeding) in {n} of {total} samples')

    # a visitor species coming straight back in right after leaving looks like a U-turn
    gone_at = {}
    for ms, uid, sp, ev, d in sorted(events):
        if ev == 'gone':
            gone_at[sp] = ms
        elif ev == 'enter' and sp in gone_at and ms - gone_at[sp] < 20000:
            issue(ms, f'{sp} comes back in {(ms - gone_at[sp]) / 1000:.0f}s after leaving')

    # far layer: one big animal at a time, crossing at a leisurely pace
    far = defaultdict(list)
    for ms, kind, st, x, y in other:
        if kind.startswith('far-'):
            far[ms].append((kind, x, y))
    if any(len(v) > 1 for v in far.values()):
        issue(t0, 'two far animals at once')
    passes, cur = [], None
    for ms in sorted(far):
        if cur and ms - cur[1] <= 1500:
            cur[1] = ms
        else:
            cur = [ms, ms, far[ms][0][0]]
            passes.append(cur)
    for a, b, kind in passes:
        cut = a == min(far) or reef[-1]['ms'] - b < 2000  # still crossing when the trace started / ended
        if not cut and not (25 <= (b - a) / 1000 <= 120):
            issue(a, f'{kind} takes {(b - a) / 1000:.0f}s to cross')
        ys = [y for ms in far if a <= ms <= b for _, _, y in far[ms]]
        if ys and (min(ys) < SURFACE_Y + 20 or max(ys) > FLOOR_Y - 50):
            issue(a, f'{kind} leaves the far band (y {min(ys):.0f}-{max(ys):.0f})')
    print(f'\n## Far layer\n\n- {len(passes)} passes: ' + ', '.join(f'{k[4:]} {(b - a) / 1000:.0f}s' for a, b, k in passes[:20]))

    # ---- night: fish asleep low down (not the anglerfish, which hunts at night) ----
    deep = {r['ms'] for r in reef if r['night'] > 0.9}
    fed = [r['ms'] for r in reef if r['food'] > 0]  # a meal wakes them; give them time to settle again
    if deep:
        print('\n## Night\n')
        rows = []
        for f in fish.values():
            if f.sp == 'angler':
                continue
            # settled in for the night: at least 20 s after the night began, not eating
            inside = [s[0] for s in f.samples if s[3] == 1]
            start = max(min(deep), inside[0] if inside else 0)  # night began, or it swam in later
            sm = [s for s in f.samples if s[0] in deep and s[0] > start + 20000 and s[3] == 1 and not s[9]
                  and not any(0 <= s[0] - m < 25000 for m in fed) and not any(0 <= s[0] - m < 15000 for m, _, _ in knocks)]
            if len(sm) < 20:
                continue
            low = sum(s[5] > FLOOR_Y - 45 for s in sm) / len(sm)
            speed = sum(math.hypot(s[6], s[7]) for s in sm) / len(sm)
            rows.append(f'{f.sp} low {low:.0%} speed {speed:.2f}')
            if low < 0.7:
                issue(sm[0][0], f'#{f.uid} {f.sp} stays up in the water at night (low only {low:.0%})')
            if speed > 0.25:
                issue(sm[0][0], f'#{f.uid} {f.sp} keeps swimming about at night (avg speed {speed:.2f})')
        trips = [e for e in events if e[3] == 'trip' and e[0] in deep]
        for ms, uid, sp, _, _ in trips:
            issue(ms, f'#{uid} {sp} goes exploring in the middle of the night')
        print('- ' + ('; '.join(rows) if rows else 'no fish long enough in view'))

    # ---- someone at the glass ----
    def sample_at(f, ms):
        best = None
        for s in f.samples:
            if s[0] <= ms + 600:
                best = s
            else:
                break
        return best if best and ms - best[0] < 1600 else None

    anemone_x = HOMES[0][1]
    if near_spans or knocks:
        print('\n## Viewer and knocks\n')
    for a, b in near_spans:
        if b - a < 8000:
            continue
        came, delays = [], {'R': [], 'V': []}
        for f in fish.values():
            s0 = sample_at(f, a + 400)
            if not s0 or s0[3] != 1:
                continue
            look = [e for e in f.events if e[1] == 'look' and a <= e[0] <= b]
            asleep_then = min(reef, key=lambda r: abs(r['ms'] - a))['night'] > 0.6
            if s0[1] == 'R' and f.sp != 'angler' and not look and not asleep_then:
                issue(a, f'#{f.uid} {f.sp} resident in view ignores the viewer')
            if not look:
                continue
            delays[s0[1]].append((look[0][0] - a) / 1000)
            # then: in front of the glass (clownfish: over its anemone) most of the time
            hov = [s for s in f.samples if look[0][0] + 6000 <= s[0] <= b and s[3] == 1 and not s[9]]
            if len(hov) >= 5:
                if f.sp == 'clownfish':
                    ok = sum(abs(s[4] - anemone_x) < 30 and s[5] < FLOOR_Y - 25 for s in hov) / len(hov)
                else:
                    ok = sum(80 <= s[4] <= W - 80 for s in hov) / len(hov)
                came.append(f'{f.sp} {ok:.0%}')
                if ok < 0.6:
                    issue(a, f'#{f.uid} {f.sp} came to the glass but stayed only {ok:.0%} of the time')
        avg = lambda v: f'{sum(v) / len(v):.1f}s' if v else '-'
        print(f'- {(a - t0) / 1000:.0f}s viewer {(b - a) / 1000:.0f}s: residents come after {avg(delays["R"])}, '
              f'visitors {avg(delays["V"])}; at the glass: {", ".join(came) or "-"}')
    for ms, kx, ky in knocks:
        rows = []
        for f in fish.values():
            sc = [e for e in f.events if e[1] == 'scared' and abs(e[0] - ms) < 50]
            if not sc:
                continue
            s0, s1 = sample_at(f, ms), sample_at(f, ms + 1300)
            if not s0 or not s1:
                continue
            d0, d1 = math.hypot(s0[4] - kx, s0[5] - ky), math.hypot(s1[4] - kx, s1[5] - ky)
            if f.sp == 'clownfish':
                if abs(s1[4] - anemone_x) > 40:
                    issue(ms, f'#{f.uid} clownfish doesn\'t hide in its anemone when knocked')
            elif d1 < d0 + 15 and 45 < s1[4] < W - 45 and SURFACE_Y + 25 < s1[5] < FLOOR_Y - 25:  # not cornered
                issue(ms, f'#{f.uid} {f.sp} doesn\'t dart away from a knock ({d0:.0f} -> {d1:.0f}px)')
            nxt = min([k[0] for k in knocks if k[0] > ms], default=10 ** 12)
            calm = [e for e in f.events if e[1] == 'calm' and ms < e[0] < min(ms + 12000, nxt)]
            back = None
            if calm:
                near = [s for s in f.samples if ms + 1500 <= s[0] <= calm[0][0]]
                back = min((math.hypot(s[4] - kx, s[5] - ky) for s in near), default=999)
                if f.sp == 'clownfish':  # peeks from its anemone instead
                    back = min((abs(s[4] - anemone_x) for s in near), default=999)
                if back > 60:
                    issue(ms, f'#{f.uid} {f.sp} curious about a knock but comes only {back:.0f}px close')
            rows.append(f'{f.sp} {d0:.0f}->{d1:.0f}' + (f' back {back:.0f}' if back is not None else ' (not curious)'))
        print(f'- {(ms - t0) / 1000:.0f}s knock at {kx:.0f},{ky:.0f}: ' + ('; '.join(rows) or 'nobody near'))

    # ---- families: suitors, pairs, eggs, young following their parent ----
    fam = [e for e in events if e[3] in ('suitor', 'pair', 'lay', 'hatch', 'fledge', 'mate', 'fry', 'kid', 'kiss', 'bubble')]
    if fam:
        print('\n## Families\n')
        counts = defaultdict(int)
        for ms, uid, sp, ev, d in fam:
            counts[ev if uid else 'reef ' + ev] += 1
        print('- ' + ', '.join(f'{k} {v}' for k, v in sorted(counts.items())))
        for ms, uid, sp, ev, d in fam:
            if uid == 0 and ev == 'lay':
                r = min(reef, key=lambda r: abs(r['ms'] - ms))
                if r['night'] > 0.3:
                    issue(ms, f'{sp} laid eggs at night')
        by_uid_ms = {}
        for f in fish.values():
            for s in f.samples:
                by_uid_ms[(f.uid, s[0])] = s
        busy = [m for m, _, _ in knocks] + [r['ms'] for r in reef if r['food'] > 0]
        night_set = {r['ms'] for r in reef if r['night'] > 0.3}  # asleep by the home, not following
        for f in fish.values():
            fol = [s for s in f.samples if s[1] in 'MF' and s[3] == 1 and s[11] and s[0] not in night_set
                   and not any(0 <= s[0] - m < 12000 for m in busy)]
            pairs = [(s, by_uid_ms.get((s[11], s[0]))) for s in fol]
            pairs = [(s, l) for s, l in pairs if l and l[3] == 1]
            if len(pairs) < 20:
                continue
            lim = 90 if f.sp == 'tetras' else 60  # a school following a school is wider
            near = sum(math.hypot(s[4] - l[4], s[5] - l[5]) < lim for s, l in pairs) / len(pairs)
            if near < 0.7:
                issue(pairs[0][0][0], f'#{f.uid} {f.sp} ({"mate" if pairs[0][0][1] == "M" else "young"}) '
                                      f'stays with its resident only {near:.0%} of the time')
        # more fish in the array than fit
        per_ms = defaultdict(int)
        for f in fish.values():
            for s in f.samples:
                per_ms[s[0]] += 1
        if per_ms and max(per_ms.values()) > 12:
            issue(t0, f'{max(per_ms.values())} fish at once (array holds 12)')

    # ---- residents: stays and trips in reef time ----
    print('\n## Residents: stays and trips (reef clock)\n')
    stays, trips_len = [], []
    for f in fish.values():
        res = [s for s in f.samples if s[1] == 'R']
        if not res:
            continue
        st = epoch_at(reef, res[0][0])
        tr = f.ev('trip')
        if tr:
            stays.append((f.sp, epoch_at(reef, tr[0][0]) - st))
    # away time: from a "gone" after a trip to the next "back" of the same species
    last_trip = {}
    for ms, uid, sp, ev, d in sorted(events):
        if ev == 'trip':
            last_trip[sp] = ms
        elif ev == 'back' and sp in last_trip:
            trips_len.append((sp, epoch_at(reef, ms) - epoch_at(reef, last_trip.pop(sp))))
    for sp, s in stays:
        print(f'- {sp}: in view {s / 60:.1f} min before a trip')
        if s < STAY_S[0] * 0.9:
            issue(t0, f'{sp} went exploring after only {s / 60:.1f} reef-min in view')
    for sp, s in trips_len:
        print(f'- {sp}: away {s / 60:.1f} min')
    if not stays and not trips_len:
        print('- (none in this trace)')

    # ---- event timeline ----
    print('\n## Roster events\n')
    for ms, uid, sp, ev, d in sorted(events):
        if ev in ('enter', 'start', 'back', 'settle', 'trip', 'gone'):
            extra = f' {d}' if d is not None else ''
            print(f'- {fmt_t(ms, t0)} #{uid} {sp} {ev}{extra}')

    print('\n## Possible problems\n')
    if not issues:
        print('- none')
    for ms, what in sorted(issues):
        print(f'- {fmt_t(ms, t0)} {what}')


if __name__ == '__main__':
    main(sys.argv[1])
