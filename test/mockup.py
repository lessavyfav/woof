# WOOF's screen, mocked up for Tim's OK before it's built: Heaven's Gates' layout and colours (hg_screen.c), the text
# in the OP-1's own font (opfont_render.py, from Heaven's Gates; the firmware's opfont.svg read at render time, never
# copied here). Two ideas for the window: A, CURVE (the model's curve at the set DRIVE, the part the playing reaches bright)
# and B, SCOPE (the output's waveform over the input's, from the demo clips).
#   python3 mockup.py <opfont.svg> <clips dir> <out.png>
import math, os, sys, wave, struct
from PIL import Image, ImageDraw, ImageFont
HERE = os.path.dirname(os.path.abspath(__file__))
import importlib.util
def _load(name, path):                        # by path: Heaven's Gates' test/ has a gen_tables.py of its own, which writes
    spec = importlib.util.spec_from_file_location(name, path); m = importlib.util.module_from_spec(spec)   # its tables
    spec.loader.exec_module(m); return m                                                                  # on import
G = _load('woof_tables', os.path.join(HERE, 'gen_tables.py'))
sys.path.insert(0, HERE)                      # opfont_render (this folder's copy) imports opfont_svg from here
R = _load('woof_opfont_render', os.path.join(HERE, 'opfont_render.py'))

WHITE, BLUE, GREEN, LGREY, ORANGE = (255, 255, 255), (0x69, 0x8E, 0xFF), (0x00, 0xED, 0x95), (0xB0, 0xB0, 0xBC), (0xFF, 0x5B, 0x37)
GREY, LEAK = (0x73, 0x74, 0x7F), (0x36, 0x4B, 0x92)
D_BLUE, D_GREEN, D_LGREY, D_ORANGE = (0x2A, 0x37, 0x60), (0x0B, 0x5A, 0x3D), (0x48, 0x48, 0x4F), (0x6A, 0x2A, 0x1E)
BRIGHT, DIM = (BLUE, GREEN, LGREY, ORANGE), (D_BLUE, D_GREEN, D_LGREY, D_ORANGE)
COL_X = (14, 99, 183, 268)
ROW_Y = ((77, 92), (113, 128))
BOX_Y = ((71, 107), (107, 143))
WX0, WX1, WT, WB = 8, 312, 24, 62            # the window: 304 units wide, 38 tall
WC, WH = (WT + WB) / 2, (WB - WT) / 2

def curve(model, drive):
    """y(x), x and y in -1..1: the model's curve at this DRIVE (no filters), what the window's CURVE draws"""
    i = round(drive * 64)
    if model == 'ruff': g = 10 ** (G.GAIN_DB['TAPE'][i] / 20); return lambda x: G.f_tape(g * x)
    if model == 'growl': g = 10 ** (G.GAIN_DB['TUBE'][i] / 20); return lambda x: G.f_tube(g * x)
    if model == 'bark':
        g1, g2 = 10 ** (G.GAIN1_DB[i] / 20), 10 ** (G.GAIN_DB['AMP'][i] / 20)
        return lambda x: G.f_amp2(g2 * G.f_amp1(g1 * x))
    if model == 'snarl': g = 10 ** (G.GAIN_DB['DIST'][i] / 20); return lambda x: G.f_dist(g * x)
    if model == 'howl': g = 10 ** (G.GAIN_DB['FUZZ'][i] / 20); return lambda x: G.f_fuzz(g * x)
    if model == 'whine': g = 10 ** (G.GAIN_DB['WHINE'][i] / 20); return lambda x: G.f_fold(g * G.f_diode(x))
    if model == 'bite':                       # 16-bit, the dropped bits, the wrap
        d = drive; dt = 0.6 * d + 0.4 * d * d; nb = int(4.5 + 8.5 * dt); g = 10 ** (G.bite(i) / 20)
        def f(x):
            v = int(round(g * x * 32767)); v = ((v + 32768) & 0xFFFF) - 32768
            return (v & ~((1 << nb) - 1)) / 32768
        return f
    return lambda x: x

def wav(path):
    w = wave.open(path); n = w.getnframes(); data = struct.unpack('<%dh' % n, w.readframes(n)); return data

class Frame:
    def __init__(self, font, S):
        self.font, self.S = font, S
        self.im = Image.new('RGB', (round(320 * S), round(160 * S)), (0, 0, 0)); self.d = ImageDraw.Draw(self.im)
    def text(self, x, y, size, s, col, align=0): R.draw_text(self.d, self.font, x, y, size, align, s, col, self.S)
    def line(self, pts, col, w=0.8): self.d.line([(x * self.S, y * self.S) for x, y in pts], fill=col, width=max(1, round(w * self.S)), joint='curve')
    def rect(self, x0, y0, x1, y1, col): self.d.rectangle((x0 * self.S, y0 * self.S, x1 * self.S, y1 * self.S), fill=col)
    def box(self, x0, y0, x1, y1, col):
        k = 2.5
        self.line([(x0 + k, y0), (x1 - k, y0), (x1, y0 + k), (x1, y1 - k), (x1 - k, y1), (x0 + k, y1), (x0, y1 - k), (x0, y0 + k), (x0 + k, y0)], col)

def page(f, names, values, shift, bypass=False, fat=False):
    f.text(8, 5, 12, 'woof', WHITE)
    f.text(99, 6, 11, 'bypass', GREEN if bypass else D_GREEN)          # green's push
    f.text(183, 6, 11, 'fat', LGREY if fat else D_LGREY)                # white's push
    f.text(275, 7, 11, '<', D_LGREY); f.text(281, 6, 11, 'push', D_LGREY)
    for row in range(2):
        lit = row == shift
        for i in range(4):
            col = BRIGHT[i] if lit else DIM[i]
            f.text(COL_X[i], ROW_Y[row][0], 11, names[row * 4 + i], col)
            f.text(COL_X[i], ROW_Y[row][1], 11, values[row * 4 + i], col)
    f.box(WX0 - 0.5, BOX_Y[shift][0], WX1 + 0.5, BOX_Y[shift][1], LGREY)

def win_curve(f, model, drive, reach=0.6, bypass=False):
    """A: the curve across the window, x = the input (-full .. +full scale), y = the output; the part the playing
    reaches (its peaks, ~ -4 dBFS here) bright, the rest dim; a dim centre line"""
    fn = (lambda x: x) if bypass else curve(model, drive)
    f.line([(WX0, WC), (WX1, WC)], D_LGREY)
    n = 609
    pts = []
    for k in range(n):
        x = -1 + 2 * k / (n - 1); y = max(-1, min(1, fn(x)))
        pts.append((x, (WX0 + (x + 1) / 2 * (WX1 - WX0), WC - y * WH)))
    lit = [p for x, p in pts if abs(x) <= reach]
    left = [p for x, p in pts if x <= -reach]; right = [p for x, p in pts if x >= reach]
    f.line(left, LEAK, 1.2); f.line(right, LEAK, 1.2)
    f.line(lit, LEAK if bypass else BLUE, 1.6)
    for s in (-1, 1):                                          # the playing's reach: two ticks on the centre line
        X = WX0 + (s * reach + 1) / 2 * (WX1 - WX0); f.line([(X, WC - 2.5), (X, WC + 2.5)], GREY)

def win_scope(f, dry, out, t):
    """B: ~20 ms of the output as filled columns from the centre line (bright), the input behind it (dim), triggered on
    the input's rising zero crossing, scaled so the louder of the two fills the window"""
    i0 = int(t * 44100)
    while not (dry[i0 - 1] < 0 <= dry[i0]): i0 += 1
    n, cols = 882, 304
    pk = max(max(abs(v) for v in dry[i0:i0 + n]), max(abs(v) for v in out[i0 + 15:i0 + 15 + n]))
    gain = 32768 / pk * 0.95
    for c in range(cols):
        j = i0 + c * n // cols
        a, b = dry[j] / 32768 * gain, out[j + 15] / 32768 * gain
        X = WX0 + c + 0.5
        f.rect(X - 0.5, min(WC, WC - a * WH), X + 0.5, max(WC, WC - a * WH), LEAK)
        f.rect(X - 0.5, min(WC, WC - max(-1, min(1, b)) * WH), X + 0.5, max(WC, WC - max(-1, min(1, b)) * WH), BLUE)
    f.line([(WX0, WC), (WX1, WC)], D_LGREY)

def main():
    font = R.load_font(sys.argv[1]); clips, out = sys.argv[2], sys.argv[3]
    W, SS = 752, 4; S = W / 320 * SS
    dry = wav(os.path.join(clips, 'woof-0-dry.wav'))
    shift_names = ['low cut', 'high cut', 'comp', 'level']   # OUTPUT runs past the box: LEVEL
    shift_vals = ['80 hz', '12k', '40%', '+0 db']
    def names(model): return ['model', 'drive', 'op' if model == 'bite' else 'tone', 'mix'] + shift_names
    scenes = []
    for model, drive, tone, cap in [('ruff', .64, '50%', 'RUFF at 64 %'), ('whine', .8, '760 hz', 'WHINE at 80 %, TONE in Hz'),
                                    ('bite', .9, 'xor 70%', 'BITE at 90 %, white is OP')]:
        vals = [model, '%d%%' % round(drive * 100), tone, '100%'] + shift_vals
        f = Frame(font, S); win_curve(f, model, drive); page(f, names(model), vals, 0)
        scenes.append((f, 'A, CURVE: ' + cap))
        o = wav(os.path.join(clips, 'woof-%d-%s.wav' % ({'ruff': 1, 'whine': 6, 'bite': 7}[model], model)))
        f = Frame(font, S); win_scope(f, dry, o, drive * 12); page(f, names(model), vals, 0)
        scenes.append((f, 'B, SCOPE: ' + cap))
    vals = ['growl', '55%', '50%', '100%'] + shift_vals
    f = Frame(font, S); win_curve(f, 'growl', .55); page(f, names('growl'), vals, 1, fat=True)
    scenes.append((f, 'Shift held; white push: FAT on'))
    vals = ['snarl', '70%', '50%', '100%'] + shift_vals
    f = Frame(font, S); win_curve(f, 'snarl', .7, bypass=True); page(f, names('snarl'), vals, 0, bypass=True)
    scenes.append((f, 'Green push: BYPASS (the curve goes straight)'))
    Wd, Ht, pad, cap = W, W // 2, 28, 40
    rows = (len(scenes) + 1) // 2
    sheet = Image.new('RGB', (2 * Wd + 3 * pad, rows * (Ht + cap) + (rows + 1) * pad), (28, 28, 30))
    d = ImageDraw.Draw(sheet); hf = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 21, index=0)
    for k, (f, t) in enumerate(scenes):
        cx = pad + (k % 2) * (Wd + pad); cy = pad + (k // 2) * (Ht + cap + pad)
        d.text((cx, cy), t, font=hf, fill=(200, 200, 205))
        sheet.paste(f.im.resize((Wd, Ht), Image.LANCZOS), (cx, cy + cap))
    sheet.save(out); print('saved', out, sheet.size)

if __name__ == '__main__': main()
