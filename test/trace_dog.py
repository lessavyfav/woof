# A line drawing on black (Tim's dogs: white, red, blue strokes) -> an SVG of centre-line strokes, in the same
# 540 x 532 frame as his first dog's SVG. Each colour is thinned to a 1 px skeleton (Zhang-Suen), walked into chains,
# thinned again (Douglas-Peucker) and written as M / L paths.
#   python3 trace_dog.py <drawing.png> <out.svg> <check.png>
import sys, math
from PIL import Image, ImageDraw
SRC, OUT, CHECK = sys.argv[1:4]
FW, FH = 540, 532                 # the SVG's frame (his first dog's)
UP = 2                            # traced at 2x the frame for accuracy
TOL = 0.35                        # thinning, frame units
MINLEN = 2.0                      # drop chains shorter than this (frame units)
COL = {1: '#ffffff', 2: '#ff2400', 3: '#1e7be0'}

im = Image.open(SRC).convert('RGB')
W, H = FW * UP, FH * UP
sm = im.resize((W, H), Image.LANCZOS); px = sm.load()
masks = {1: set(), 2: set(), 3: set()}
for y in range(H):
    for x in range(W):
        r, g, b = px[x, y]
        if max(r, g, b) < 75: continue
        if r - max(g, b) > 60: masks[2].add((x, y))
        elif b - r > 45: masks[3].add((x, y))
        else: masks[1].add((x, y))

N8 = [(0, -1), (1, -1), (1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0), (-1, -1)]   # p2 .. p9
def thin(P):
    P = set(P)
    while True:
        changed = False
        for step in (0, 1):
            rm = []
            for (x, y) in P:
                n = [(x + dx, y + dy) in P for dx, dy in N8]
                B = sum(n)
                if B < 2 or B > 6: continue
                if sum(1 for i in range(8) if not n[i] and n[(i + 1) % 8]) != 1: continue
                p2, p3, p4, p5, p6, p7, p8, p9 = n
                if step == 0 and ((p2 and p4 and p6) or (p4 and p6 and p8)): continue
                if step == 1 and ((p2 and p4 and p8) or (p2 and p6 and p8)): continue
                rm.append((x, y))
            if rm: P.difference_update(rm); changed = True
        if not changed: return P

def chains(P):
    nb = lambda p: [(p[0] + dx, p[1] + dy) for dx, dy in N8 if (p[0] + dx, p[1] + dy) in P]
    deg = {p: len(nb(p)) for p in P}
    seen, out = set(), []
    starts = sorted([p for p in P if deg[p] == 1]) + sorted(P)
    for s in starts:
        if s in seen: continue
        ch = [s]; seen.add(s)
        old = [q for q in nb(s) if q in seen and q != s]           # joins a stroke already walked
        if old: ch.insert(0, old[0])
        cur, prev = s, None
        while True:
            cand = [q for q in nb(cur) if q not in seen]
            if not cand:
                end = [q for q in nb(cur) if q in seen and q not in ch[-3:]]
                if end: ch.append(end[0])
                break
            def cost(q):
                c = abs(q[0] - cur[0]) + abs(q[1] - cur[1])        # 4-neighbours first
                if prev:
                    a = (cur[0] - prev[0], cur[1] - prev[1]); b = (q[0] - cur[0], q[1] - cur[1])
                    c += 0.5 * (1 - (a[0] * b[0] + a[1] * b[1]) / (math.hypot(*a) * math.hypot(*b)))
                return c
            q = min(cand, key=cost)
            ch.append(q); seen.add(q); prev, cur = cur, q
        out.append(ch)
    return out

def dp(pl, tol):
    if len(pl) < 3: return pl
    a, b = pl[0], pl[-1]; L = math.dist(a, b)
    d = lambda p: math.dist(p, a) if L < 1e-9 else abs((b[0] - a[0]) * (a[1] - p[1]) - (a[0] - p[0]) * (b[1] - a[1])) / L
    i = max(range(1, len(pl) - 1), key=lambda k: d(pl[k]))
    return [a, b] if d(pl[i]) <= tol else dp(pl[:i + 1], tol)[:-1] + dp(pl[i:], tol)

paths = []
for c, m in masks.items():
    sk = thin(m)
    for ch in chains(sk):
        pts = [((x + 0.5) / UP, (y + 0.5) / UP) for x, y in ch]
        length = sum(math.dist(a, b) for a, b in zip(pts, pts[1:]))
        if length < MINLEN: continue
        paths.append((c, dp(pts, TOL)))
with open(OUT, 'w') as f:
    f.write('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 %d %d" width="%d" height="%d">\n' % (FW, FH, FW, FH))
    f.write('  <g id="root" data-cx="270.0" data-cy="266.0">\n')
    for i, (c, pl) in enumerate(paths):
        d = 'M ' + ' L '.join('%.2f %.2f' % p for p in pl)
        f.write('    <path id="path-%d" d="%s" fill="none" stroke="%s" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round" />\n' % (i + 1, d, COL[c]))
    f.write('  </g>\n</svg>\n')
# the check: the original and the trace side by side, at the original's size
S = im.size[0] / FW
tr = Image.new('RGB', im.size, (0, 0, 0)); d = ImageDraw.Draw(tr)
for c, pl in paths: d.line([(x * S, y * S) for x, y in pl], fill=COL[c], width=5, joint='curve')
both = Image.new('RGB', (im.size[0] * 2, im.size[1])); both.paste(im, (0, 0)); both.paste(tr, (im.size[0], 0))
both.resize((both.size[0] // 2, both.size[1] // 2), Image.LANCZOS).save(CHECK)
print('%s: %d strokes (%s), %d points' % (OUT, len(paths), ', '.join('%d %s' % (sum(1 for c, _ in paths if c == k), n) for k, n in ((1, 'white'), (2, 'red'), (3, 'blue'))), sum(len(p) for _, p in paths)))
