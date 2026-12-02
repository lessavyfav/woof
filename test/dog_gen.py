# Woof's dogs -> woof/wf_dog.h, the tables wf_screen.c draws from (0.10: three dogs, by DRIVE).
#   python3 dog_gen.py ../woof/wf_dog.h
# Which drawings, where they sit and how they move are in dog_poses.py. Each drawing is traced from Tim's bitmap
# (trace_dog.py) and split into parts (dog_parts.py: art/*-parts.svg, a group per part with its pivot). Here every
# stroke is placed in the screen's units, flattened and thinned (Douglas-Peucker, TOL), and each part's move becomes a
# matrix per mouth level per frame. A stroke across parts keeps two parts and a weight per point, and the screen
# blends the two moves (so it stretches); everything else moves with its part. (0.7 .. 0.9: one dog, the strokes
# across parts moved here, per level.)
import sys, os, re, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dog_poses as P

OUT = sys.argv[1]
TOL = 0.3                                 # thinning: a point within this (screen units) of the line is dropped
BLEND = 2.0                               # a stroke across parts blends them over this (screen units) at a seam
Q4 = 16                                   # points: screen units x 16

def mat(tr, c):                           # SVG: translate(tx ty) translate(c) rotate scale translate(-c)
    tx, ty = tr.get('tx', 0), tr.get('ty', 0); r = math.radians(tr.get('rotate', 0))
    sx, sy = tr.get('scaleX', 1), tr.get('scaleY', 1); co, si = math.cos(r), math.sin(r)
    a, b, c2, d = co * sx, si * sx, -si * sy, co * sy
    return [a, c2, tx + c[0] - (a * c[0] + c2 * c[1]), b, d, ty + c[1] - (b * c[0] + d * c[1])]
def mul(m, n):                            # m after n
    return [m[0] * n[0] + m[1] * n[3], m[0] * n[1] + m[1] * n[4], m[0] * n[2] + m[1] * n[5] + m[2],
            m[3] * n[0] + m[4] * n[3], m[3] * n[1] + m[4] * n[4], m[3] * n[2] + m[4] * n[5] + m[5]]

def dp(pl, tol):                          # Douglas-Peucker: the indices kept
    def rec(i0, i1):
        a, b = pl[i0], pl[i1]; L = math.dist(a, b); best, bi = -1, None
        for i in range(i0 + 1, i1):
            p = pl[i]
            d = math.dist(p, a) if L < 1e-9 else abs((b[0] - a[0]) * (a[1] - p[1]) - (a[0] - p[0]) * (b[1] - a[1])) / L
            if d > best: best, bi = d, i
        if bi is None or best <= tol: return [i0, i1]
        return rec(i0, bi)[:-1] + rec(bi, i1)
    return rec(0, len(pl) - 1) if len(pl) > 2 else list(range(len(pl)))

pts, pws, pls, mats, dogs = [], [], [], [], []
for D in P.DOGS:
    src = open(os.path.join(P.ART, D['svg'])).read()
    rootm = re.search(r'<g id="root" data-cx="([\d.]+)" data-cy="([\d.]+)"', src)
    ROOT = (float(rootm.group(1)), float(rootm.group(2)))
    parts = []                            # (name, pivot)
    sx, sy = D['shift']
    def scr(x, y): return ((x + sx) * P.K + P.OX, (y + sy) * P.K + P.OY)
    first_pl, segs, rest = len(pls), 0, {}
    for g in re.finditer(r'<g id="part-([a-z0-9]+)"[^>]*data-cx="([\d.]+)" data-cy="([\d.]+)">(.*?)</g>', src, re.S):
        pi = len(parts); parts.append((g.group(1), (float(g.group(2)), float(g.group(3)))))
        for m in re.finditer(r'<path id="(path-\w+)" d="([^"]+)" fill="none" stroke="#([0-9a-f]{6})"(?: data-parts="([\d,]+)")?(?: data-blend="(\d+),(\d+)")?', g.group(4)):
            r, gg, b = (int(m.group(3)[i:i + 2], 16) for i in (0, 2, 4))
            col = 1 if r - max(gg, b) > 60 else 2 if b - r > 45 else 0          # white, Woof's orange, Woof's blue
            t = m.group(2).split()
            assert all(c in 'ML' for c in t[0::3]), 'only M / L paths (traced): ' + m.group(1)
            pl = [scr(float(t[i + 1]), float(t[i + 2])) for i in range(0, len(t), 3)]
            arc = [0.0]
            for a, c in zip(pl, pl[1:]): arc.append(arc[-1] + math.dist(a, c))
            if arc[-1] < 0.4: continue
            if m.group(5):                # stretched from part A at its start to part B at its end
                A, B = int(m.group(5)), int(m.group(6))
                pw = [(A, B, min(255, round(255 * s / arc[-1]))) for s in arc]
            elif m.group(4):              # a part per point: blend the parts near each point
                labs = [int(v) for v in m.group(4).split(',')]; assert len(labs) == len(pl), m.group(1)
                pw = []
                for i in range(len(pl)):
                    near = [labs[j] for j in range(len(pl)) if abs(arc[j] - arc[i]) <= BLEND]
                    top = sorted(set(near), key=lambda k: (-near.count(k), k))
                    a = top[0]; b = top[1] if len(top) > 1 else a
                    na, nb = near.count(a), (near.count(b) if b != a else 0)
                    pw.append((a, b, round(255 * nb / (na + nb))))
            else: pw = [(pi, pi, 0)] * len(pl)
            keep = dp(pl, TOL)
            pls.append((len(pts), len(keep), col))
            for i in keep: pts.append((round(pl[i][0] * Q4), round(pl[i][1] * Q4))); pws.append(pw[i])
            for i in range(len(pl)): rest.setdefault(pw[i][0], []).append(pl[i])   # for the hand-overs (by part index)
            segs += len(keep) - 1
    m0 = len(mats)
    ox, oy = P.OX + P.K * sx, P.OY + P.K * sy
    for lv in range(P.LEVELS):
        for k in range(D['phases']):
            pose = D['pose'](lv / (P.LEVELS - 1), k)
            mr = mat(pose.get('root', {}), ROOT)
            local = {n: mat(pose.get(n, {}), piv) for n, piv in parts}
            for n, piv in parts:
                mm = local[n]
                if n in D['parent']: mm = mul(local[D['parent'][n]], mm)
                a, b, t1, c, d, t2 = mul(mr, mm)        # in screen units: s' = A s + K t + o - A o
                mats.append((a, b, c, d, P.K * t1 + ox - (a * ox + b * oy), P.K * t2 + oy - (c * ox + d * oy)))
    dogs.append(dict(name=D['name'], pl0=first_pl, npl=len(pls) - first_pl, m0=m0, nparts=len(parts), phases=D['phases'],
                     tip=D['tip'], x1=D['x1'], segs=segs, names=[n for n, _ in parts], rest={parts[i][0]: v for i, v in rest.items()},
                     piv={n: scr(*pv) for n, pv in parts}, parent=D['parent']))
    print('%s: %d strokes, %d lines, parts %s' % (D['name'], dogs[-1]['npl'], segs, ' '.join(n for n, _ in parts)))

# the hand-overs (0.11; Tim: "as if the animator had also animated the pose transitions"; growl to bark at a third
# of DRIVE, bark to rage at 80 %, the screen's DOG_B1 / DOG_B2): for each part, the move
# (a turn and a scale about its pivot, and a shift) that best lays one dog's part over the next dog's (the least
# mean distance both ways, searched on a grid, then finer; a part with no real match stays). Turning DRIVE through
# the band around each steps through DOG_STEPS frames: the first dog's parts moving toward the next one's pose, then the next dog,
# posed as the first, moving into its own. A part the first dog doesn't have (the rage's tongue) grows out of the jaw;
# the spit waits until it's done.
STEPS = P.STEPS
def near_mean(A, B):                      # the mean distance from each point of A to the nearest of B
    grid = {}
    for x, y in B: grid.setdefault((int(x // 3), int(y // 3)), []).append((x, y))
    tot = 0.0
    for x, y in A:
        gx, gy = int(x // 3), int(y // 3); best = 1e9
        for r in range(0, 8):
            for i in range(gx - r, gx + r + 1):
                for j in range(gy - r, gy + r + 1):
                    if max(abs(i - gx), abs(j - gy)) != r: continue
                    for q in grid.get((i, j), ()): best = min(best, (q[0] - x) ** 2 + (q[1] - y) ** 2)
            if best < (3 * r) ** 2: break
        tot += min(best, 900) ** 0.5
    return tot / len(A)
def sim(th, sc, tx, ty, piv):             # a turn and a scale about piv, then a shift: (a, b, c, d, e, f)
    co, si = math.cos(math.radians(th)) * sc, math.sin(math.radians(th)) * sc
    return (co, -si, si, co, piv[0] - (co * piv[0] - si * piv[1]) + tx, piv[1] - (si * piv[0] + co * piv[1]) + ty)
def app(m, p): return (m[0] * p[0] + m[1] * p[1] + m[4], m[2] * p[0] + m[3] * p[1] + m[5])
LIMIT = {'jaw': 40, 'snout': 40}            # the most a part may turn (degrees): the mouth swings, the rest only nudges
def fit(A, B, piv, lim=10):
    A = A[::max(1, len(A) // 70)]; B = B[::max(1, len(B) // 70)]
    cA = (sum(x for x, _ in A) / len(A), sum(y for _, y in A) / len(A)); cB = (sum(x for x, _ in B) / len(B), sum(y for _, y in B) / len(B))
    def cost(th, sc, tx, ty):
        if abs(th) > lim or abs(sc - 1) > 0.15: return 1e9
        m = sim(th, sc, tx, ty, piv); A2 = [app(m, p) for p in A]
        return near_mean(A2, B) + near_mean(B, A2) + 0.02 * abs(th) + 3 * abs(sc - 1) + 0.05 * math.hypot(tx, ty)   # small moves win ties
    def centred(th, sc):                  # the shift that lays the centres over each other
        m = sim(th, sc, 0, 0, piv); c = app(m, cA); return cB[0] - c[0], cB[1] - c[1]
    best = None
    for th in range(-lim, lim + 1, 2 if lim <= 10 else 4):
        for sc in (0.85, 0.92, 1.0, 1.08, 1.16):
            tx, ty = centred(th, sc); c = cost(th, sc, tx, ty)
            if best is None or c < best[0]: best = (c, th, sc, tx, ty)
    for step in (2, 1, 0.5):
        c0, th0, sc0, tx0, ty0 = best
        for dth in (-step, 0, step):
            for dsc in (-0.02 * step, 0, 0.02 * step):
                for dtx in (-step, 0, step):
                    for dty in (-step, 0, step):
                        c = cost(th0 + dth, sc0 + dsc, tx0 + dtx, ty0 + dty)
                        if c < best[0]: best = (c, th0 + dth, sc0 + dsc, tx0 + dtx, ty0 + dty)
    return best[1:], best[0]
trans = []                                # per hand-over: per step, the drawn dog and each of its parts' moves
for ia, ib in ((0, 1), (1, 2)):
    A, B = dogs[ia], dogs[ib]; fab, fba = {}, {}
    for n in A['names']:
        if n in B['rest'] and n in A['rest']:
            lim = LIMIT.get(n, 10)
            fab[n], ca = fit(A['rest'][n], B['rest'][n], A['piv'][n], lim); fba[n], cb = fit(B['rest'][n], A['rest'][n], B['piv'][n], lim)
            if max(ca, cb) > 6: fab[n] = fba[n] = (0, 1, 0, 0)   # no real match (the head's and neck's few lines): it stays
            print('  %s -> %s %-6s turn %5.1f scale %.2f shift %5.1f %5.1f (fit %.2f); back turn %5.1f' % (A['name'], B['name'], n, *fab[n], ca, fba[n][0]))
    steps = []
    for k in range(1, STEPS + 1):
        t = k / (STEPS + 1)
        if t < 0.5:                       # the first dog, moving toward the next one's pose
            D, f, amt = A, fab, t
        else:                             # the next dog, posed as the first, moving into its own
            D, f, amt = B, fba, 1 - t
        ms = []
        for n in D['names']:
            if n in f: th, sc, tx, ty = f[n]; ms.append(sim(th * amt, 1 + (sc - 1) * amt, tx * amt, ty * amt, D['piv'][n]))
            elif n.startswith('spit'): ms.append(sim(0, 1, 600, 0, D['piv'][n]))          # spit: after (off the canvas)
            else:                         # a part the first dog hasn't got: grows out of its parent (the tongue)
                par = D['parent'].get(n, 'jaw'); th, sc, tx, ty = f.get(par, (0, 1, 0, 0))
                g = sim(th * amt, 1 + (sc - 1) * amt, tx * amt, ty * amt, D['piv'][par])
                grow = max(0.15, 1 - 2 * amt); gm = sim(0, grow, 0, 0, D['piv'][n])
                ms.append((g[0] * gm[0] + g[1] * gm[2], g[0] * gm[1] + g[1] * gm[3], g[2] * gm[0] + g[3] * gm[2], g[2] * gm[1] + g[3] * gm[3],
                           g[0] * gm[4] + g[1] * gm[5] + g[4], g[2] * gm[4] + g[3] * gm[5] + g[5]))
        steps.append((dogs.index(D), ms))
    trans.append(steps)

at = [round(32767 * 10 ** ((P.LO_DB + (P.HI_DB - P.LO_DB) * (k + 0.5) / (P.LEVELS - 1)) / 20)) for k in range(P.LEVELS - 1)]
def q(m): return (round(m[0] * 16384), round(m[1] * 16384), round(m[2] * 16384), round(m[3] * 16384), round(m[4] * Q4), round(m[5] * Q4))
assert all(abs(v) < 32767 for m in mats for v in q(m)) and len(pts) < 65536
with open(OUT, 'w') as f:
    f.write('/* Woof\'s dogs (0.10), made by test/dog_gen.py from Tim\'s drawings (art/, traced) and test/dog_poses.py: don\'t edit,\n')
    f.write(' * run it again. Points in screen units x %d; each part\'s move per mouth level per frame as a matrix (Q14) and\n' % Q4)
    f.write(' * a move (x %d). A point moves with part a, blended toward part b by w / 256 (a stroke across parts stretches). */\n' % Q4)
    f.write('#ifndef WF_DOG_H\n#define WF_DOG_H\n#include <stdint.h>\n')
    f.write('#define DOG_LEVELS %d\n#define DOG_N %d\n#define DOG_SEGS %d   /* the most lines a frame */\n' % (P.LEVELS, len(dogs), max(d['segs'] for d in dogs)))
    f.write('typedef struct { uint16_t first; uint8_t n, col; } dog_pl;          /* col: 0 white, 1 Woof\'s orange, 2 Woof\'s blue */\n')
    f.write('typedef struct { uint16_t pl0, npl, m0; uint8_t nparts, phases; int16_t tipx, tipy, x1; } dog_t;   /* tip, x1: x 16 */\n')
    f.write('/* the input\'s level (peak, 0..32767) for each step up: %s dBFS */\n' % ', '.join('%.0f' % (P.LO_DB + (P.HI_DB - P.LO_DB) * (k + 0.5) / (P.LEVELS - 1)) for k in range(P.LEVELS - 1)))
    f.write('static const int16_t dog_at[DOG_LEVELS - 1] = { %s };\n' % ', '.join(map(str, at)))
    f.write('static const dog_t dogs[DOG_N] = {   /* %s */\n' % ', '.join(d['name'] for d in dogs))
    for d in dogs:
        f.write('    { %d, %d, %d, %d, %d, %d, %d, %d },\n' % (d['pl0'], d['npl'], d['m0'], d['nparts'], d['phases'], round(d['tip'][0] * Q4), round(d['tip'][1] * Q4), round(d['x1'] * Q4)))
    f.write('};\nstatic const int16_t dog_pt[%d] = {\n' % (2 * len(pts)))
    flat = [v for p in pts for v in p]
    for i in range(0, len(flat), 18): f.write('    ' + ', '.join(map(str, flat[i:i + 18])) + ',\n')
    f.write('};\nstatic const uint16_t dog_pw[%d] = {   /* a | b << 4 | w << 8 */\n' % len(pws))
    for i in range(0, len(pws), 14): f.write('    ' + ', '.join(str(a | b << 4 | w << 8) for a, b, w in pws[i:i + 14]) + ',\n')
    f.write('};\nstatic const dog_pl dog_pls[%d] = {\n' % len(pls))
    for i in range(0, len(pls), 7): f.write('    ' + ' '.join('{ %d, %d, %d },' % p for p in pls[i:i + 7]) + '\n')
    f.write('};\nstatic const int16_t dog_m[%d][6] = {   /* x\' = (a x + b y) >> 14 + e, y\' = (c x + d y) >> 14 + f */\n' % len(mats))
    for i in range(0, len(mats), 4): f.write('   ' + ''.join(' { %d, %d, %d, %d, %d, %d },' % q(m) for m in mats[i:i + 4]) + '\n')
    f.write('};\n/* the hand-overs (growl to bark, bark to rage): per step, the dog drawn and each of its parts\' move, applied\n')
    f.write(' * after its pose (Q14, x %d; a dog with fewer parts leaves the rest zero) */\n#define DOG_STEPS %d\n' % (Q4, STEPS))
    f.write('static const uint8_t dog_tr_id[2][DOG_STEPS] = { %s };\n' % ', '.join('{ %s }' % ', '.join(str(i) for i, _ in st) for st in trans))
    NP = max(d['nparts'] for d in dogs)
    f.write('static const int16_t dog_tr[2][DOG_STEPS][%d][6] = {\n' % NP)
    for st in trans:
        f.write('  {\n')
        for i, ms in st:
            ms = list(ms) + [(1, 0, 0, 1, 0, 0)] * (NP - len(ms))
            f.write('   {' + ''.join(' { %d, %d, %d, %d, %d, %d },' % (round(m[0] * 16384), round(m[1] * 16384), round(m[2] * 16384), round(m[3] * 16384), round(m[4] * Q4), round(m[5] * Q4)) for m in ms) + ' },\n')
        f.write('  },\n')
    f.write('};\n#endif\n')
size = len(pts) * 4 + len(pws) * 2 + len(pls) * 4 + len(mats) * 12 + len(dogs) * 16
print('%s: %d dogs, %d points, %d strokes, %d matrices, at most %d lines a frame, %d bytes of tables' % (OUT, len(dogs), len(pts), len(pls), len(mats), max(d['segs'] for d in dogs), size))
