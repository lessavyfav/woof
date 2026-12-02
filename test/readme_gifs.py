# WOOF's README GIFs (run from test/ after building ./preview):
#   python3 readme_gifs.py <opfont.svg> <media dir>
#   models.gif: MODEL turned through the seven, the groove running; drive.gif: SNARL with DRIVE 0 -> 100 %
import sys, os
sys.path.insert(0, os.getcwd())
import opfont_render as R                                # this folder's copy
from PIL import Image
font = R.load_font(sys.argv[1]); outdir = sys.argv[2]
W = 640; S = W / 320 * 3
for name, scene, n, dur in (('models', 'models', 84, 90), ('drive', 'drive', 60, 80)):
    frames = [R.frame(font, '%s:%d' % (scene, i), S).resize((W, W // 2), Image.LANCZOS) for i in range(n)]
    pal = frames[0].quantize(colors=96, method=Image.Quantize.MEDIANCUT)
    q = [f.quantize(palette=pal, dither=Image.Dither.NONE) for f in frames]
    out = os.path.join(outdir, name + '.gif')
    q[0].save(out, save_all=True, append_images=q[1:], duration=dur, loop=0, optimize=True)
    print(out, len(q), os.path.getsize(out) // 1024, 'KB')
