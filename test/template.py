# WOOF: drawing templates for Tim's dog (the canvas: the dog, its speech bubble, the waveform inside it), at 4x the OP-1's
# 320 x 160 units, in both layouts: A, two knob rows as Heaven's Gates (a short canvas), B, one row that Shift swaps as
# Sketch+ (a tall canvas). The canvas is marked with a dashed outline and a unit grid every 10 units, faint.
#   python3 template.py <opfont.svg> <out dir>
import os, sys
from PIL import Image, ImageDraw, ImageFont
HERE = os.path.dirname(os.path.abspath(__file__))
import importlib.util
spec = importlib.util.spec_from_file_location('woof_mockup', os.path.join(HERE, 'mockup.py')); M = importlib.util.module_from_spec(spec)
sys.argv = sys.argv[:1] + sys.argv[1:]; spec.loader.exec_module(M)

def dashed(f, x0, y0, x1, y1, col):
    L = 3
    for (ax, ay, bx, by) in ((x0, y0, x1, y0), (x1, y0, x1, y1), (x1, y1, x0, y1), (x0, y1, x0, y0)):
        n = int(max(abs(bx - ax), abs(by - ay)) / L)
        for k in range(0, n, 2):
            t0, t1 = k / n, min(1, (k + 1) / n)
            f.line([(ax + (bx - ax) * t0, ay + (by - ay) * t0), (ax + (bx - ax) * t1, ay + (by - ay) * t1)], col)

def grid(f, x0, y0, x1, y1):
    c = (0x1C, 0x1C, 0x22)
    for x in range(int(x0), int(x1) + 1, 10): f.line([(x, y0), (x, y1)], c, 0.5)
    for y in range(int(y0), int(y1) + 1, 10): f.line([(x0, y), (x1, y)], c, 0.5)

def main():
    font = M.R.load_font(sys.argv[1]); out = sys.argv[2]
    S = 4                                                   # 4 px a unit: 1280 x 640
    names = ['model', 'drive', 'tone', 'mix', 'low cut', 'high cut', 'comp', 'level']
    vals = ['ruff', '64%', '50%', '100%', '80 hz', '12k', '40%', '+0 db']
    hf = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 26, index=0)
    made = []
    # A: Heaven's Gates' two rows (the box at 71 .. 107, the Shift row under it): the canvas 8 .. 312 x 20 .. 67
    f = M.Frame(font, S); grid(f, 8, 20, 312, 67); dashed(f, 8, 20, 312, 67, M.GREY); M.page(f, names, vals, 0)
    p = os.path.join(out, 'woof-canvas-A-two-rows.png'); f.im.save(p); made.append((p, 'A: two rows, as Heaven\'s Gates. Canvas 304 x 47 units'))
    # B: Sketch+'s one row (its box at 107 .. 143; Shift swaps the row's names and values): the canvas 8 .. 312 x 20 .. 103
    f = M.Frame(font, S); grid(f, 8, 20, 312, 103); dashed(f, 8, 20, 312, 103, M.GREY)
    f.text(8, 5, 12, 'woof', M.WHITE); f.text(99, 6, 11, 'bypass', M.D_GREEN); f.text(183, 6, 11, 'fat', M.D_LGREY)
    f.text(275, 7, 11, '<', M.D_LGREY); f.text(281, 6, 11, 'push', M.D_LGREY)
    for i in range(4):
        f.text(M.COL_X[i], 113, 11, names[i], M.BRIGHT[i]); f.text(M.COL_X[i], 128, 11, vals[i], M.BRIGHT[i])
    f.box(7.5, 107, 312.5, 143, M.LGREY)
    p = os.path.join(out, 'woof-canvas-B-one-row.png'); f.im.save(p); made.append((p, 'B: one row that Shift swaps, as Sketch+. Canvas 304 x 83 units'))
    # the two on one sheet, captioned
    W, H, pad, cap = 1280, 640, 30, 44
    sheet = Image.new('RGB', (W + 2 * pad, 2 * (H + cap) + 3 * pad), (28, 28, 30)); d = ImageDraw.Draw(sheet)
    for k, (p, t) in enumerate(made):
        y = pad + k * (H + cap + pad); d.text((pad, y), t, font=hf, fill=(200, 200, 205)); sheet.paste(Image.open(p), (pad, y + cap))
    sp = os.path.join(out, 'woof-canvas-templates.png'); sheet.save(sp); print('saved', sp, [m[0] for m in made])

main()
