# WOOF's screens as the OP-1 draws them: the plugin's own lines and texts (./preview <scene>) with the text in the OP-1's
# own stroke font (opfont_render.py, from Heaven's Gates; the firmware's opfont.svg read at render time, never copied here).
#   python3 woof_render.py --font <opfont.svg> --preview <dir with ./preview> --out <dir> [scene ...]; --sheet makes a captioned sheet
import argparse, os, sys, importlib.util
from PIL import Image, ImageDraw, ImageFont
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)                                 # opfont_render imports opfont_svg from here
spec = importlib.util.spec_from_file_location('woof_opfont_render', os.path.join(HERE, 'opfont_render.py'))
R = importlib.util.module_from_spec(spec); spec.loader.exec_module(R)
SCENES = [('ruff', 'RUFF at 64 %: the waveform lives in the bubble (the dog is to come)'), ('whine', 'WHINE at 80 %: TONE as a percentage, as the others'),
          ('bite', 'BITE at 90 %: white is OP'), ('shift', 'Shift held: LOW CUT, HIGH CUT, COMP, LEVEL'),
          ('latched', 'A quick tap of Shift: latched'), ('bypass', 'Orange push: BYPASS'),
          ('howl', 'HOWL at 70 %'), ('off', 'The effect switched off')]
ap = argparse.ArgumentParser()
ap.add_argument('--font', required=True); ap.add_argument('--preview', required=True); ap.add_argument('--out', required=True)
ap.add_argument('--sheet'); ap.add_argument('scenes', nargs='*')
a = ap.parse_args()
font = R.load_font(a.font); os.makedirs(a.out, exist_ok=True); os.chdir(a.preview)
W, SS = 752, 4; S = W / 320 * SS
names = a.scenes or [s for s, _ in SCENES]
made = []
for sc in names:
    im = R.frame(font, sc, S).resize((W, W // 2), Image.LANCZOS)
    p = os.path.join(a.out, 'woof-%s.png' % sc.replace(':', '-')); im.save(p); made.append((p, dict(SCENES).get(sc, sc))); print('saved', p)
if a.sheet:
    Ht, pad, cap = W // 2, 28, 40
    rows = (len(made) + 1) // 2
    sheet = Image.new('RGB', (2 * W + 3 * pad, rows * (Ht + cap) + (rows + 1) * pad), (28, 28, 30))
    d = ImageDraw.Draw(sheet); hf = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 21, index=0)
    for k, (p, t) in enumerate(made):
        cx = pad + (k % 2) * (W + pad); cy = pad + (k // 2) * (Ht + cap + pad)
        d.text((cx, cy), t, font=hf, fill=(200, 200, 205)); sheet.paste(Image.open(p).convert('RGB'), (cx, cy + cap))
    sheet.save(a.sheet); print('saved', a.sheet, sheet.size)
