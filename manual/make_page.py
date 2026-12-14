# Woof's manual page in the hundekraft manual's format (its manual.css, encoder cards, figures and key images,
# GPL-3.0 from hundekraft.github.io/op1-workshop), laid out as Heaven's Gates' and Bitsy's pages (landscape A4, a section a
# page, text left, knobs and screens right). The screens come from the plugin's own screen code (test/woof_render.py).
# The text follows ../MANUAL.md; change both together.
# Run from manual/, after building test/preview: python3 make_page.py [--font <opfont.svg>] [--pdf] [--rev r1]
#   --font renders the screens into img/ first (needs the firmware's opfont.svg; the font itself is never copied)
#   --pdf  prints index.html to "Woof <version> manual[ <rev>].pdf" with Chrome
import argparse, html, json, os, subprocess
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
VERSION = json.load(open(os.path.join(ROOT, 'woof', 'plugin.json')))['version']

def key(name, alt=None): return '<img class="okey" src="keys/%s.png" alt="%s" title="%s">' % (name, alt or name, alt or name)
def chipkey(name): return '<span class="okey okey-text" title="%s">%s</span>' % (name, name)
SHIFT, T3 = chipkey('Shift'), chipkey('T3')
def enc(c, name): return '<span class="enc enc-%s">%s</span>' % (c, name)
B, G, W, O = enc('b', 'blue'), enc('g', 'green'), enc('w', 'white'), enc('o', 'orange')
S = '<b>Shift</b>'
DASH = '<span class="none">–</span>'

FIG = [0]
def fig(img, alt, cap):
    FIG[0] += 1
    return ('<figure class="screen"><img src="img/%s" width="752" height="376" alt="%s"><figcaption><b>Fig. %d</b> %s'
            '</figcaption></figure>' % (img, html.escape(alt), FIG[0], cap))

def card(c, name, does, shift=None, push=None):
    s = '<div class="enccard"><img class="knobcap" src="keys/knob-%s.png" alt=""><div><b>%s</b><p>%s</p>' % (c, name, does)
    if shift: s += '<p class="shift"><b>%s + turn:</b> %s</p>' % (SHIFT, shift)
    if push: s += '<p class="push"><b>Push:</b> %s</p>' % push
    return s + '</div></div>'

def sheet(title, left, right, anchor='', cls=''):
    return ('<section class="sheet %s"><h4%s>%s</h4><div class="cols"><div class="l">%s</div><div class="r">%s</div></div></section>'
            % (cls, ' id="%s"' % anchor if anchor else '', title, left, right))

def glance(title, rows):
    h = '<div class="glance"><h5>%s</h5><table><colgroup><col class="g0"><col><col><col><col></colgroup><thead><tr><th></th>' % title
    h += ''.join('<th>%s</th>' % e for e in (B, G, W, O)) + '</tr></thead><tbody>'
    for name, cells in rows:
        h += '<tr><th>%s</th>%s</tr>' % (name, ''.join('<td>%s</td>' % (c or DASH) for c in cells))
    return h + '</tbody></table></div>'

def table(head, rows, cls='', cols=None):
    h = '<div class="table"><table class="%s">' % cls
    if cols: h += '<colgroup>%s</colgroup>' % ''.join('<col class="%s">' % c for c in cols)
    h += '<thead><tr>%s</tr></thead><tbody>' % ''.join('<th>%s</th>' % x for x in head)
    for r in rows: h += '<tr>%s</tr>' % ''.join('<td>%s</td>' % (c or DASH) for c in r)
    return h + '</tbody></table></div>'

def quick():
    m = glance('Woof', [
        ('Turn', ('Model', 'Drive', 'Tone', 'Mix')),
        (SHIFT + ' + turn', ('Low cut', 'High cut', 'Comp', 'Level')),
        ('Push', ('', '', '', 'Bypass'))])
    cards = [
        ('Load it', f'{SHIFT} + {T3}, pick <b class="in">woof</b> as the effect on a synth, the drums or the master, and play. It starts as RUFF, DRIVE 50 %, TONE 50 %, MIX 100 %.'),
        ('Pick a model', f'Turn {B}: RUFF, GROWL, BARK, SNARL, HOWL, WHINE and BITE (see <em>The models</em>).'),
        ('Set the grit', f'Turn {G} for DRIVE and {W} for TONE. The level stays put as DRIVE goes up.'),
        ('Shape what comes out', f'Hold {SHIFT}, or tap it to keep it on, for LOW CUT, HIGH CUT, COMP and LEVEL (see <em>The Shift row</em>).'),
        ('Compare', f'Push {O} for BYPASS and hear your sound without Woof. Push again to bring it back.')]
    lis = ''.join('<li><b>%s</b><p>%s</p></li>' % c for c in cards)
    return f"""<section class="hg-quick">
<h4 id="quick">Quick start</h4>
<ol class="qs-steps">{lis}</ol>
<div class="maps">{m}</div>
</section>"""

def page():
    FIG[0] = 0
    what = sheet('What is this?', """
<p class="lede">Woof is a drive effect. It turns your sound up into something that can't take it, a tape, a valve, an amp, a fuzz pedal or a number with too few bits, and the sound breaks up. How it breaks up is the model you pick: seven of them, from warm and soft to torn and digital.</p>
<p><b>How it works.</b> Each model has its own clipping curve, the shape that squashes the sound once it's too loud, and its own EQ before and after it. DRIVE sets how hard the sound hits the curve. Woof keeps the level steady while you turn DRIVE up, so DRIVE changes the grit, not the volume. RUFF is the exception: tape gets louder as it's pushed.</p>
<p>After the model come MIX, against your dry sound, then LOW CUT, HIGH CUT, a compressor and the output level, on everything.</p>""",
        fig('woof-default.png', 'Woof as it loads: MODEL RUFF, DRIVE 50 %, TONE 50 %, MIX 100 %, Pippi and the sound in a speech bubble.', 'As it loads: RUFF, DRIVE 50 %.'), 'what', 'first')
    knobs = sheet('The knobs', f"""
<p class="loadline"><em>Load</em>{SHIFT} <span>+</span> {T3} <span>pick</span> <b>woof</b> <span>on a synth, the drums or the master</span></p>
<ul class="tight"><li><b>MODEL</b> turns round: past BITE comes RUFF again.</li>
<li><b>DRIVE</b> is how hard the sound hits the model. What it does at the top depends on the model (see <em>The models</em>).</li>
<li><b>TONE</b> is each model's own tone control. On BITE the {W} knob is <b>OP</b> instead (see <em>WHINE and BITE</em>).</li>
<li><b>MIX</b> is Woof against your dry sound. At 100 % you hear only Woof.</li></ul>
<p><b>{S}:</b> hold it, or tap it to keep the {S} row on until you tap it again. Leaving the page turns it off. The push still works while it's on.</p>
<p>Woof needs hundekraft 3.3.1 or newer.</p>""",
        '<div class="enccards">'
        + card('b', 'MODEL', 'RUFF, GROWL, BARK, SNARL, HOWL, WHINE, BITE.', 'LOW CUT')
        + card('g', 'DRIVE', '0 to 100 %: how hard it hits.', 'HIGH CUT')
        + card('w', 'TONE', "0 to 100 %, each model's own. BITE: OP.", 'COMP')
        + card('o', 'MIX', '0 to 100 %: Woof against your dry sound.', 'LEVEL', 'BYPASS')
        + '</div>', 'knobs')
    models = sheet('The models', table(['Model', 'What it is', 'TONE'], [
        ['RUFF', 'Tape. Bright and dense, the highs hit it first and the lows bump at 100 Hz. Pushed harder it gets louder.', 'Dark to bright, around 1 kHz'],
        ['GROWL', 'A valve. Soft and uneven clipping that sags under hard hits, rolled off over 5.5 kHz.', 'Dark to bright, around 1 kHz'],
        ['BARK', 'An amp: two gain stages into a speaker, with a thump at 110 Hz.', 'Presence at 2.4 kHz, and the speaker opens from 4 to 8 kHz'],
        ['SNARL', 'Distortion. Hard clipping, like an op-amp pedal.', 'A low-pass from 500 Hz to 12 kHz'],
        ['HOWL', 'Fuzz. Huge gain with the mids scooped out. It sputters as notes fade.', 'From the lows to the highs'],
        ['WHINE', 'Feedback: it rings, ducks and chokes on itself, into a wavefolder and a torn speaker.', 'Where the whine sits'],
        ['BITE', 'Bits: dropped, wrapped and scrambled.', 'OP: AND, XOR or OR']], 'models', ('m1', 'm2', 'm3')),
        fig('woof-growl.png', 'GROWL at 55 %: rounded, uneven peaks.', 'GROWL at 55 %.')
        + fig('woof-bark.png', 'BARK at 60 %: the speaker shapes the wave.', 'BARK at 60 %.')
        + fig('woof-howl.png', 'HOWL at 70 %: the wave nearly square.', 'HOWL at 70 %.'), 'models', 'figs3')
    wb = sheet('WHINE and BITE', f"""
<p><b>WHINE</b> flattens the dynamics first, so whatever you play hits it at the same level. Then a feedback loop rings at two resonant modes, like a speaker breaking up. The mode your playing feeds most wins and whines. The loop ducks under each hit and swells back as it fades. When it runs away, it chokes itself and lets go. A wavefolder and a torn speaker cone come after it. The lows you put in come back clean underneath.</p>
<ul class="tight"><li><b>TONE</b> tunes the whine, from 104 to 860 Hz. It sweeps like a resonant filter.</li>
<li><b>DRIVE</b> turns up the feedback and the resonance.</li>
<li>About a second after you stop playing, WHINE goes quiet.</li></ul>
<p><b>BITE</b> treats the sound as a 16-bit number and breaks it. DRIVE drops the low bits, from about 4 up to 13 of them, and past 80 % it turns the number up until it wraps round from loud to quiet.</p>
<p>The {W} knob is <b>OP</b>. It mixes the sound with scrambled pieces of itself through a logic operator: the first third of the knob is <b>AND</b>, the middle <b>XOR</b>, the last <b>OR</b>. How far into its third the knob is sets how much. The screen shows the operator and that amount, for example XOR 71%.</p>
<ul class="tight"><li><b>AND</b> clears bits wherever the piece has a 0.</li>
<li><b>XOR</b> flips bits wherever the piece has a 1.</li>
<li><b>OR</b> sets bits wherever the piece has a 1.</li></ul>
<p>The pieces get longer as DRIVE goes up, from 2 samples to about 6 milliseconds.</p>""",
        fig('woof-whine.png', 'WHINE at 80 %: TONE 50 %, the wave ringing.', 'WHINE at 80 %: the loop ringing.')
        + fig('woof-bite.png', 'BITE at 90 %: the white knob reads OP, XOR 71%.', 'BITE at 90 %: OP at XOR 71%.'), 'whine-bite', 'figs2')
    shift = sheet('The Shift row', f"""
<p>Hold or tap {S}.</p>
<ul class="tight"><li><b>LOW CUT</b> takes out the lows: OFF, then 20, 30, 40, 60, 80, 100, 150, 200, 300, 400 and 600 Hz, turning right.</li>
<li><b>HIGH CUT</b> takes out the highs. It goes the other way: OFF is all the way right, and turning left rolls the highs back through 16k, 12k, 10k, 8k, 6k, 5k, 4k, 3k, 2k, 1.5k and 1k.</li>
<li><b>COMP</b> squeezes what comes out. Turned up, it acts on more of the sound and harder, and makes up most of the level it takes.</li>
<li><b>LEVEL</b> is the output, from -24 to +12 dB. It starts at 0 dB.</li></ul>
<p>All four come after the model and MIX, on the dry and the Woof sound together. The cuts are 12 dB per octave.</p>""",
        fig('woof-shift-default.png', 'Shift held as Woof loads: LOW CUT OFF, HIGH CUT OFF, COMP 0 %, LEVEL 0 DB.', 'As it loads: nothing cut, no COMP, 0 dB.')
        + fig('woof-shift.png', 'Shift held: LOW CUT 80 HZ, HIGH CUT 12K, COMP 40 %, LEVEL 0 DB.', 'LOW CUT 80 Hz, HIGH CUT 12k, COMP 40 %.'), 'shift', 'figs2')
    screen = sheet('The screen', """
<p>Pippi, the dog, barks your sound into a speech bubble as it plays: what comes out in bright blue, what goes in dimmer behind it. It's scaled to fill the bubble, so you see the shape, not the level.</p>
<p><b>BYPASS</b> at the top lights up while orange's push has Woof bypassed. The switch is smooth, with no click.</p>
<p>When the effect is switched off on the OP-1, the screen says FX OFF.</p>""",
        fig('woof-bypass.png', 'BYPASS lit in orange: the wave in the bubble is the dry sound.', 'Orange pushed: BYPASS.')
        + fig('woof-off.png', 'FX OFF over the screen.', 'The effect switched off.'), 'screen', 'figs2')
    history = sheet('Where this comes from', """
<p>Engineers have long driven <b>tape</b> hard on purpose. It rounds off the peaks and packs the sound denser.</p>
<p>Guitar amps of the 1950s were never meant to distort. Players turned them up anyway, and the <b>valves</b> rounded the wave off, softly and unevenly. Some went further: Link Wray punched holes in his amp's speaker for "Rumble" (1958), and Dave Davies of the Kinks slashed his with a razor blade for "You Really Got Me" (1964).</p>
<p><b>Fuzz</b> started as a fault. A broken channel in a Nashville studio's mixing desk fuzzed Grady Martin's solo on Marty Robbins' "Don't Worry" (1961). Gibson's Maestro Fuzz-Tone made the fault into a pedal in 1962, and "(I Can't Get No) Satisfaction" made it famous in 1965.</p>""", """
<p>Later <b>distortion</b> pedals clipped the sound hard with op-amps and diodes, the ProCo RAT among them. Guitarists from Pete Townshend to Jimi Hendrix held the guitar up to the amp until it sang back: <b>feedback</b>.</p>
<p>Digital sound breaks differently: too few bits, a number that wraps round, data read in the wrong order. Plug-ins like Ohm Force's Ohmicide and Sonic Charge's Permut8 turned those mistakes into instruments, and they're the inspiration for WHINE and BITE.</p>
<p>Woof's models are named for a dog's voice, from a gentle RUFF to a BITE.</p>""", 'history', 'text')
    good = """<section class="sheet"><h4 id="good">Good to know</h4><ul class="tight good">
<li>Woof needs hundekraft 3.3.1 or newer.</li>
<li>On the master it works in stereo, each side through its own Woof.</li>
<li>DRIVE changes the grit, not the level, except on RUFF. Set the output with LEVEL.</li>
<li>BYPASS isn't saved: a sound always loads with Woof on.</li>
<li>While BYPASS is on, Woof does no work at all. Pushing it again starts Woof fresh, fading in from your dry sound.</li>
<li>When nothing plays, Woof rests: about a second after the last sound dies away it does almost no work, until you play, turn a knob or push BYPASS.</li>
<li>If the OP-1 ever runs short of time for Woof, it passes your sound through and lights BYPASS rather than stopping.</li></ul></section>"""
    body = f"""
<h3 id="woof" class="engine">Woof</h3>
<p class="tagline">Overdrive, distortion and fuzz, from a little grit to howling woof madness.</p>
{what}
{quick()}
{knobs}{models}{wb}{shift}{screen}{history}{good}
"""
    return f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Woof {VERSION} / Manual</title>
<link rel="stylesheet" href="css/style.css"><link rel="stylesheet" href="css/manual.css"><link rel="stylesheet" href="css/page.css">
</head><body class="manual-page">
<header><span class="wordmark">woof <span>a plugin for hundekraft</span></span><span class="edition">ORIGINAL OP–1 · R246 · WOOF {VERSION}</span></header>
<main class="manual">
<div class="manual-grid single"><article class="manual-body"><div class="eyebrow">WOOF {VERSION} / MANUAL</div>{body}
<aside class="about"><p><b>Woof {VERSION}</b> for hundekraft 3.3.1 or newer on the original OP-1 (R246). Add <code>woof.knl</code> under Your plugins in the hundekraft workshop, send it, and press {key('T1')} on the OP-1.</p><p>A community plugin, not part of hundekraft. This page follows the hundekraft manual&#x27;s layout. The screens are drawn from the plugin&#x27;s own screen code, with the OP-1&#x27;s font.</p></aside></article></div>
</main>
</body></html>
"""

SCENES = ['default', 'growl', 'bark', 'howl', 'whine', 'bite', 'shift-default', 'shift', 'bypass', 'off']

if __name__ == '__main__':
    ap = argparse.ArgumentParser(); ap.add_argument('--font'); ap.add_argument('--pdf', action='store_true'); ap.add_argument('--rev')
    a = ap.parse_args()
    if a.font:
        subprocess.run(['python3', 'woof_render.py', '--font', a.font, '--preview', '.', '--out', os.path.join(HERE, 'img')] + SCENES,
                       cwd=os.path.join(ROOT, 'test'), check=True)
    open(os.path.join(HERE, 'index.html'), 'w').write(page()); print('wrote index.html')
    if a.pdf:
        out = os.path.join(HERE, 'Woof %s manual%s.pdf' % (VERSION, ' ' + a.rev if a.rev else ''))
        chrome = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
        subprocess.run([chrome, '--headless', '--disable-gpu', '--no-pdf-header-footer', '--print-to-pdf=' + out,
                        'file://' + os.path.join(HERE, 'index.html')], check=True, capture_output=True)
        print('wrote', out)
