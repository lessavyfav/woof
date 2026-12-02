# Woof's three dogs (Tim, 2026-12-02): which drawing, where it sits, and how it moves. DRIVE picks one: 01-growl up
# to a third, 02-bark to 80 %, 03-rage, the extreme one, above (0.10 had thirds), "increasingly mad"; each gets
# madder across its range, and in-betweens hand one over to the next (dog_gen.py fits them). Each dog has LEVELS mouth levels (the
# input's level, quiet to loud) and `phases` frames that cycle while it plays (a frame is 100 ms on the OP-1):
#   growl: small mouth moves, the jaw grinding side to side and gnashing open and shut, the lip twitching (Tim)
#   bark:  Tim's own bark poses (art/angry-dog-animation.ts), his growl frame to his peak bark; no cycle
#   rage:  the jaw flapping wide open and shut, the head trembling, the tongue wagging and lolling, spit flying (Tim)
# pose(o, k) gives each part's move for level o (0..1) and frame k as SVG transforms about the part's pivot
# (tx, ty, rotate in degrees, scaleX, scaleY); "root" moves the whole dog; PARENT puts a part on another (the tongue
# on the jaw). dog_gen.py turns these into wf_dog.h.
import os, re
ART = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'art')
LEVELS = 11
LO_DB, HI_DB = -36.0, -6.0               # the input's level (dBFS) for the quietest and the loudest mouth
K, OX, OY = 0.301 * 0.95, -15.105, -4.33  # SVG -> screen units for all three (0.8's layout: Tim's, 5 % smaller)
HIDE = 3000                              # a move that puts a part off the canvas (the clip takes it): spit at rest
STEPS = 6                                 # in-between frames from one dog to the next, through a band of DRIVE (0.11)

def lerp(a, b, t): return a + (b - a) * t

# the bark: Tim's four poses from his animation tool, frame 0 (the growl) to frame 2 (the peak bark)
ts = open(os.path.join(ART, 'angry-dog-animation.ts')).read()
body = ts[ts.index('const poses = ['):ts.index('];', ts.index('const poses = ['))]
TS = []
for fr in body.split('// Frame')[1:]:
    TS.append({m.group(1)[5:] if m.group(1).startswith('part-') else m.group(1):
               {k: float(v) for k, v in re.findall(r'(\w+): (-?[\d.]+)', m.group(2))}
               for m in re.finditer(r"'([a-z-]+)': \{([^}]*)\}", fr)})
def bark(o, k):
    a, b = TS[0], TS[2]
    return {p: {n: lerp(a.get(p, {}).get(n, dv), b.get(p, {}).get(n, dv), o)
                for n, dv in (('tx', 0), ('ty', 0), ('rotate', 0), ('scaleX', 1), ('scaleY', 1))} for p in set(a) | set(b)}

def growl(o, k):                          # the jaw's hinge at the mouth's back corner: + turns it open
    g = 0.4 + 0.6 * o                     # how big the moves are: some when quiet, more when loud
    side = (-1, 0, 1, 0)[k]               # grinding: the jaw slides back and forth
    snap = (1.0, -0.5, 0.8, -0.7)[k]      # gnashing: it snaps a little open and shut
    lip = (0, -1, 0.5, 1)[k]
    return {'jaw': dict(tx=5 * g * side, rotate=1.5 * o + 3 * g * snap),
            'snout': dict(ty=-2 * o + 1.2 * g * lip, rotate=-1.5 * o),   # the lip lifts as it gets louder
            'eyes': dict(scaleY=1 - 0.1 * o),
            'ears': dict(rotate=-3 * o),                                   # pinned back
            'root': dict(rotate=0.8 * g * (1, -1, 0.6, -0.6)[k])}

MOUTH = (350, 258)                        # rage: where the spit comes from
SPIT = {'spit1': (370, 223), 'spit2': (393, 238), 'spit3': (384, 272)}
def rage(o, k):                           # the jaw's hinge at the back corner: + opens; the snout's: - opens
    flap = (1, -0.6, 0.8, -1)[k]          # the jaw flaps wide open and shut, wider as it gets louder
    shake = ((1, -0.7), (-0.8, 0.9), (0.6, 0.8), (-1, -0.6))[k]
    t = 1.5 + 3 * o                       # tremors of rage
    p = {'jaw': dict(rotate=-12 + 16 * o + 8 * o * flap),
         'snout': dict(rotate=3 - 5 * o - 2.5 * o * flap),
         'tongue': dict(rotate=10 * (0.3 + o) * (1, -0.8, 0.5, -1)[k], scaleX=1 + 0.1 * o * (1, 0, -1, 0)[k]),   # wags, lolls
         'ears': dict(rotate=-4 - 2 * o * (1, -1, 1, -1)[k]),
         'eyes': dict(scaleY=1 + 0.1 * o),
         'root': dict(tx=t * shake[0], ty=t * shake[1], rotate=0.8 * o * (1, -1, 0.5, -0.7)[k])}
    for i, (name, (x, y)) in enumerate(SPIT.items()):
        if o < 0.4: p[name] = dict(tx=HIDE); continue                  # spit only when it's loud
        dx, dy = x - MOUTH[0], y - MOUTH[1]; n = (dx * dx + dy * dy) ** 0.5
        out = 12 * ((k + i) % 4)                                         # each drop flies out, then a new one
        p[name] = dict(tx=dx / n * out, ty=dy / n * out, scaleX=1 + 0.1 * ((k + i) % 4), scaleY=1 + 0.1 * ((k + i) % 4))
    return p

# shift: SVG units, before the layout (rage's head is lifted: down so its ears sit with the others'); tip: where the
# bubble's tail points (screen units); x1: the right edge of its clip (screen units)
DOGS = [
    dict(name='growl', svg='01-growl-parts.svg', shift=(0, 0), tip=(97, 66.6), x1=101, phases=4, pose=growl, parent={}),
    dict(name='bark', svg='02-bark-parts.svg', shift=(0, 0), tip=(92.6, 66.9), x1=101, phases=1, pose=bark, parent={}),
    dict(name='rage', svg='03-rage-parts.svg', shift=(4, 25), tip=(104.5, 78.5), x1=128, phases=4, pose=rage, parent={'tongue': 'jaw'}),
]
