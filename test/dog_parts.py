# Parts for a traced dog, either from a reference SVG that has them (Tim's animation tool's: groups part-* with
# pivots; every traced point takes the part of the nearest reference stroke, and a stroke whose points fall in more
# than one part keeps a part per point, data-parts, so it can stretch), or from regions (a .json: each part's polygons,
# pivot and maybe colour, tried in order; a stroke goes in the part most of its points are in, unless it's listed in
# "stretch"). The regions file can hold the fixes too.
#   python3 dog_parts.py <traced.svg> <reference.svg | regions.json> <out.svg> [<fixes.json>]
# fixes (Tim's reading of the drawing): {"split": {"path-73": "corner"}, "part": {"path-73a": "snout"},
#   "blend": {"path-73b": ["snout", "jaw"]}}: a stroke cut at its sharpest corner into a and b; a stroke put in one
#   part; a stroke that stretches from one part at its first point to another at its last (data-blend)
import sys, re, math
import json
TR, REF, OUT = sys.argv[1:4]
FIX = json.load(open(sys.argv[4])) if len(sys.argv) > 4 else {}
POLY = REF.endswith('.json')
if POLY:
    spec = json.load(open(REF)); FIX = dict(spec, **FIX)
    parts = [(n, str(spec['parts'][n]['pivot'][0]), str(spec['parts'][n]['pivot'][1]), []) for n in sorted(spec['parts'], key=spec['order'].index)]
    root = '<g id="root" data-cx="%s" data-cy="%s">' % tuple(spec['root'])
    def inside(x, y, poly):
        c = False
        for (x0, y0), (x1, y1) in zip(poly, poly[1:] + poly[:1]):
            if (y0 > y) != (y1 > y) and x < x0 + (y - y0) * (x1 - x0) / (y1 - y0): c = not c
        return c
    def colour_of(col):
        r, g, b = (int(col[i:i + 2], 16) for i in (1, 3, 5))
        return 'red' if r - max(g, b) > 60 else 'blue' if b - r > 45 else 'white'
    def label(x, y, col):
        for i, (n, _, _, _) in enumerate(parts):
            pp = spec['parts'][n]
            if pp.get('colour') and pp['colour'] != colour_of(col): continue
            if any(inside(x, y, poly) for poly in pp['polys']): return i
        return [n for n, _, _, _ in parts].index('head')
else:
    ref = open(REF).read()
    parts = []
    for g in re.finditer(r'<g id="(part-[a-z]+)"[^>]*data-cx="([\d.]+)" data-cy="([\d.]+)">(.*?)</g>', ref, re.S):
        pts = []
        for d in re.findall(r' d="([^"]+)"', g.group(4)):
            v = [float(x) for x in re.findall(r'-?\d+\.?\d*', d)]
            pts += list(zip(v[0::2], v[1::2]))
        parts.append((g.group(1)[5:], g.group(2), g.group(3), pts))
    root = re.search(r'<g id="root"[^>]*>', ref).group(0)
    GRID = 6.0                                     # a coarse grid of the reference points, for the nearest search
    grid = {}
    for pi, (_, _, _, pts) in enumerate(parts):
        for x, y in pts: grid.setdefault((int(x // GRID), int(y // GRID)), []).append((x, y, pi))
    def nearest(x, y):
        gx, gy = int(x // GRID), int(y // GRID)
        for r in range(1, 12):
            cand = [c for i in range(gx - r, gx + r + 1) for j in range(gy - r, gy + r + 1) for c in grid.get((i, j), [])]
            if cand: return min(cand, key=lambda c: (c[0] - x) ** 2 + (c[1] - y) ** 2)[2]
        return len(parts) - 1
    label = lambda x, y, col: nearest(x, y)
strokes = []
for m in re.finditer(r'<path id="(path-\d+)" d="([^"]+)" fill="none" stroke="(#[0-9a-f]{6})"', open(TR).read()):
    v = [float(x) for x in re.findall(r'-?\d+\.?\d*', m.group(2))]
    pts = list(zip(v[0::2], v[1::2]))
    lab = [label(x, y, m.group(3)) for x, y in pts]
    for _ in range(2):                         # a majority of each point and its neighbours: no single-point flips
        lab = [max(set(lab[max(0, i - 1):i + 2]), key=lab[max(0, i - 1):i + 2].count) for i in range(len(lab))]
    if POLY:                                   # one part, unless it's listed in stretch, or (stretch "auto") a fifth of
        st = FIX.get('stretch', [])            # its points (4 or more) lie in a second part
        two = sorted((lab.count(k) for k in set(lab)), reverse=True)
        keep = m.group(1) in st if st != 'auto' else len(two) > 1 and two[1] >= max(4, 0.2 * len(lab))
        if not keep: lab = [max(set(lab), key=lab.count)] * len(lab)
    pid = m.group(1)
    if FIX.get('split', {}).get(pid) == 'corner':                  # cut at the sharpest turn
        def turn(i):
            a, b, c = pts[i - 1], pts[i], pts[i + 1]
            u, v = (b[0] - a[0], b[1] - a[1]), (c[0] - b[0], c[1] - b[1])
            return -(u[0] * v[0] + u[1] * v[1]) / (math.hypot(*u) * math.hypot(*v) + 1e-9)
        k = max(range(1, len(pts) - 1), key=turn)
        for suf, pp, ll in (('a', pts[k::-1], lab[k::-1]), ('b', pts[k:], lab[k:])):   # both start at the corner
            strokes.append((pid + suf, 'M ' + ' L '.join('%.2f %.2f' % q for q in pp), m.group(3), ll))
        continue
    strokes.append((pid, m.group(2), m.group(3), lab))
pidx = {p[0]: i for i, p in enumerate(parts)}
blend = {}
for i, (pid, d, col, lab) in enumerate(strokes):
    if pid in FIX.get('part', {}): strokes[i] = (pid, d, col, [pidx[FIX['part'][pid]]] * len(lab))
    if pid in FIX.get('blend', {}):
        a, b = FIX['blend'][pid]; blend[pid] = (pidx[a], pidx[b]); strokes[i] = (pid, d, col, [pidx[a]] * len(lab))
with open(OUT, 'w') as f:
    f.write('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 540 532" width="540" height="532">\n  %s\n' % root)
    for pi, (name, cx, cy, _) in enumerate(parts):
        f.write('    <g id="part-%s" data-cx="%s" data-cy="%s">\n' % (name, cx, cy))
        for pid, d, col, lab in strokes:
            if max(set(lab), key=lab.count) != pi: continue
            extra = ' data-parts="%s"' % ','.join(map(str, lab)) if len(set(lab)) > 1 else ''
            if pid in blend: extra = ' data-blend="%d,%d"' % blend[pid]
            f.write('      <path id="%s" d="%s" fill="none" stroke="%s"%s stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round" />\n' % (pid, d, col, extra))
        f.write('    </g>\n')
    f.write('  </g>\n</svg>\n')
mixed = [(pid, sorted(set(lab))) for pid, _, _, lab in strokes if len(set(lab)) > 1]
print('%s: %d strokes; by part %s; %d across parts: %s' % (OUT, len(strokes),
      ', '.join('%s %d' % (p[0], sum(1 for s in strokes if max(set(s[3]), key=s[3].count) == i)) for i, p in enumerate(parts)),
      len(mixed), ' '.join('%s(%s)' % (pid, '+'.join(parts[i][0] for i in ls)) for pid, ls in mixed)))
