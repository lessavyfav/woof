# Developing Woof

A stereo drive FX for hundekraft on the original OP-1 (R246). Plugin id `woof`, file `woof.knl`. The user manual is [MANUAL.md](MANUAL.md); its page and PDF are built in `manual/`. The latest build is committed at the repository's root as `woof.knl`, replaced with each release.

Status: **0.16** released, Drive full set and GitHub v0.16 (Tim: "works on the OP-1") (79,576 B, sha 6c4aa51e...): dim text at 65 % (`D_LGREY` 72 72 7A, `D_ORANGE` A6 3B 24; `C_LEAK` stays). **0.15** on Drive, full set, released on GitHub (v0.15, Latest) (79,576 B, sha 063b17ab...): the screen holds still while the effect is off. Tim on 0.14: "it is working in all places". **0.14**: WHINE a third lighter (its loop at 1x), the safety net on every track. **0.13**: Pippi lip-syncs, the level picking the drawing under DRIVE's dog. **0.12**: lighter on the master, where 0.11's BARK and WHINE were muted (too slow). **0.11** released (GitHub v0.11): Tim's three dogs by DRIVE (growl to a third, bark to 80 %, rage above), each madder across its range and handed over through 6 in-betweens, each mouth moving through 11 positions with the input's level a frame (0.1 s) at a time, the growl's and rage's own moves cycling while they sound; the bubble moved right. 0.10: thirds, straight cuts; 0.9: the bark alone, retraced; 0.8 used his tool's trace; 0.7 had 6 positions and a 5 % bigger dog. **0.6** is the first public release (48,204 B, sha e381441e...). 0.4 tried on the OP-1 ("works well", but LOW CUT did nothing: 0.5 moved it after the drive); 0.6 turns HIGH CUT round (1k fully left .. OFF fully right: turning left rolls the highs back, as LOW CUT turning right rolls the lows). 0.5 and 0.6 not yet tried on the OP-1. Next: Tim's try of the three dogs on the OP-1.

## Layout

| Encoder | Turn | Shift + turn | Push |
|---|---|---|---|
| Blue | MODEL (RUFF GROWL BARK SNARL HOWL WHINE BITE) | LOW CUT | — |
| Green | DRIVE | HIGH CUT | — |
| White | TONE (BITE: the operator) | COMP | — |
| Orange | MIX | LEVEL (-24..+12 dB) | BYPASS |

One label row (Sketch+'s layout B); Shift swaps it. Header: BYPASS in orange at x 191, then `<push`.

## Files

| Path | What |
|---|---|
| `woof/woof.c` | The stereo FX; master dual mono with four `wf_state`; meter; scope ring |
| `woof/wf_dsp.c`, `.h` | The models, host-compilable fixed point |
| `woof/wf_tables.h` | Tables from `test/gen_tables.py` (pure Python) |
| `woof/wf_match.h` | Level match from `test/calib.c` (`-DWF_CALIB`, K-weighted loudness on `test/groove.h`). Regenerate tables and match after any sound change |
| `woof/wf_screen.c` | Header, row, the dog, the speech bubble with the live waveform, Shift latch, the master's `mem_sync` (from the trance gate FX), FX OFF |
| `woof/wf_dog.h` | The dogs' tables (points with their parts and weights, strokes, a matrix per part per mouth level per frame, the levels' thresholds), made by `test/dog_gen.py`: don't edit |
| `art/01-growl.png`, `02-bark.png`, `03-rage.png` | Tim's three dogs as he drew them (white, red and blue lines on black, 1809 x 1781) |
| `art/02-bark.svg`, `02-bark-parts.svg`, `02-bark-fixes.json` | The bark traced (`test/trace_dog.py`), then in parts (`test/dog_parts.py`, from his tool's SVG, with Tim's reading of the mouth in the fixes) |
| `art/01-growl*.{svg,json}`, `03-rage*.{svg,json}` | The growl and the rage traced, their parts as regions (`*-parts.json`: polygons, pivots, colours), and in parts |
| `test/dog_poses.py` | The three dogs: which drawing, where it sits, its bubble tail, and how each part moves per level and frame |
| `art/angry-dog.svg`, `angry-dog-animation.ts` | Exported from Tim's animation tool: its own trace of 02-bark in six parts with pivots (the parts' reference since 0.9), and his four bark poses. `test/dog_gen.py` turns parts and poses into `wf_dog.h` |
| `woof/wf_fx.h` | State shared by the FX and its screen |
| `test/fx_test.c` | Host tests (99 checks) |
| `test/preview.c`, `woof_render.py` | Screens in the OP-1 font (`preview <scene>[ <frame>]` prints a frame's lines and texts; the renderer draws them) |
| `test/opfont_render.py`, `opfont_svg.py` | The OP-1 font renderer, from Heaven's Gates |
| `test/readme_banner.py`, `readme_banner_montage.py`, `readme_gifs.py` | The README's card, its animated banner (four features cut together from `preview`'s `models`, `drive`, `cuts` and `bypassing` scenes, from `design/templates/readme/`) and GIFs (`media/`) |
| `test/mockup.py`, `template.py` | The first screen mockup; drawing templates for the canvas |
| `manual/make_page.py` | The manual's page and PDF, from the same text as MANUAL.md |
| `test/clips.c`, `alias.c` | Rendered clips and aliasing measurements |

## The dog (0.7)

Tim draws a dog as line strokes in his animation tool, grouped in parts (ears, eyes, snout, jaw, head, neck) with pivots, and poses them in frames. `test/dog_gen.py` reads its SVG and poses, places it (`K`, `OX`, `OY`: Tim's layout, x 0 .. 101, the neck off the bottom; `SMALLER` from the bottom-left corner), flattens and thins every stroke (0.3 units), and makes `DOG_LEVELS` mouth positions from his frame 0 (the growl) to frame 2 (the peak bark): one matrix per part each, and the strokes he redrew per frame (the mouth's inside) per level. The screen moves the mouth toward the input's peak (`wf_st.in_env`, set in `woof.c` before the drive, instant up and 100 ms down) a frame at a time: a frame holds 100 ms and moves at most 5 positions up or 2 down, and a hit (3 or more up) starts one at once, so it steps like drawn frames with in-betweens. Strokes are clipped to the corner as they're drawn.

Since 0.9 the strokes are our own trace of his bitmap: `trace_dog.py` thins each colour to a 1 px skeleton and walks it into strokes in his tool's 540 x 532 frame; `dog_parts.py` gives each point the part of the nearest stroke in his tool's SVG, keeps a part per point for a stroke across parts (it stretches), and applies a fixes file (split a stroke at its corner, put one in a part, stretch one from one part to another along its length).

```sh
cd test
python3 trace_dog.py ../art/02-bark.png ../art/02-bark.svg <check.png>
python3 dog_parts.py ../art/02-bark.svg ../art/angry-dog.svg ../art/02-bark-parts.svg ../art/02-bark-fixes.json
python3 dog_parts.py ../art/01-growl.svg ../art/01-growl-parts.json ../art/01-growl-parts.svg   # and 03-rage
python3 dog_gen.py ../woof/wf_dog.h
```

Since 0.13 DRIVE picks the top dog and the level the drawing under it (`DOG_GROWL_AT`, `DOG_BARK_AT` in `wf_screen.c`: mouth levels up to 2 the growl, up to 6 the bark), one drawing a frame, so the mouth lip-syncs through the drawings. Since 0.10 there are three (`test/dog_poses.py`), picked by DRIVE (0.11: 01-growl to a third, 02-bark to 80 %, 03-rage above; `DOG_B1`, `DOG_B2` in `wf_screen.c`). Across its range a dog gets madder (the mouth's level scaled 0.6 .. 1 and raised 0 .. 3). Around each change (`DOG_BAND`, 5 % either side) DRIVE steps through `DOG_STEPS` in-betweens: `dog_gen.py` fits, for each part, a turn, scale and shift that lays it over the next dog's (big turns only for the jaw and snout; a part with no real match stays), and `dog_tr` holds each step's moves, applied after the pose. Each has `phases` frames that cycle one each 100 ms while its mouth is open (the growl's grinding and gnashing, the rage's flapping, trembling, tongue and spit; the bark has one). A part's move is a matrix per level per frame (`dog_m`); a point moves with its part, or blends two parts' moves by its weight (`dog_pw`), which the screen does as it draws. The spit hides off the canvas (the clip takes it) when it's quiet.

## Words

- Page 1: MODEL `OP1_FX_STEPS(7)` (wrapping), DRIVE, TONE, MIX. Defaults `[2341, 16384, 16384, 32767]`.
- Word 5 LOW CUT (12 steps: OFF, 20 .. 600 Hz), word 6 HIGH CUT (12 steps: 1k .. 16k, OFF; the default `31402` is OFF; until 0.5 it ran OFF, 16k .. 1k, so a sound saved then loads with its HIGH CUT mirrored), word 7 COMP bits 0..6 (0..100), LEVEL bits 8..14 (0..36, 24 = 0 dB). Bit 7 unused since 0.4; bit 15 crashes R246.
- Orange push: `OP1_PRESS_LATCH`, BYPASS (not saved).

## Chain order

The drive first (pre-EQ, gain, 2x curve, post-EQ, TONE, level match), then MIX against the delayed dry, then on dry and wet together: LOW CUT, HIGH CUT (two one-poles each, 12 dB/oct), COMP, LEVEL, BYPASS's crossfade. Until 0.4 LOW CUT was a single pole on the input, into the drive, which grew the lows back (under 1 dB off at 40 Hz, 5 dB on BARK at 600 Hz); `fx_test.c` now checks 18 dB off under 120 Hz at 600 Hz on every model.

## Shift latch (FX, from the screen)

An FX gets no key input. The screen polls `op1_shift_held`: a tap is Shift down and up within 172 blocks with no word changed. While latched, the screen puts each page-1 word back and steps the Shift value (MODEL step for step; the others one step per 328 Q15 units). Render plays `wf_st.lw` meanwhile. 300 blocks without a frame releases the latch.

## Build

```sh
cp -r woof <hundekraft-source>/ext/kennel/synth_sdk/plugins/woof
cd <hundekraft-source>/ext/kennel
PATH=<bfin-elf toolchain>/bin:$PATH python3 tools/kennel/pack.py synth_sdk/plugins/woof -o build/woof.knl
```

Seven imports, as the trance gate FX minus `op1_fx_push_bit`. Check `bfin-elf-nm -u`: an 8-word copy loop once became `_memcpy`.

## Tests and screens

```sh
cd test
SDK=<hundekraft-source>/ext/kennel/synth_sdk
cc -std=gnu99 -DOP1_HOST -I mock -I ../woof -I $SDK fx_test.c harness.c ../woof/woof.c ../woof/wf_dsp.c ../woof/wf_screen.c -lm -o fx_test && ./fx_test
cc -O2 -DWF_CALIB -I../woof calib.c ../woof/wf_dsp.c -lm -o calib && ./calib > ../woof/wf_match.h
cc -O2 -I../woof clips.c ../woof/wf_dsp.c -lm -o clips && ./clips <out dir>
cc -std=gnu99 -DOP1_HOST -I mock -I ../woof -I $SDK preview.c harness.c ../woof/woof.c ../woof/wf_dsp.c ../woof/wf_screen.c -lm -o preview
python3 woof_render.py --font <opfont.svg> --preview . --out <dir> --sheet sheet.png
python3 readme_gifs.py <opfont.svg> ../media
python3 readme_banner_montage.py <opfont.svg> ../media/banner.gif
```

The renderers read the OP-1's own font from your firmware (`content/display/opfont.svg` in the R246 image); it is never copied into this repository. `manual/make_page.py --font <opfont.svg> --pdf` renders the manual's screens and prints its PDF with Chrome.

## To check on the OP-1

- The latch's knob redirect (R246's detent size on FX knobs).
- CPU (0.12): every model on the master, the monitor's page 5 (clock screen, Shift + help, then T1). Kennel's limit is 193,000 cycles a block for the whole stereo call; on the host BARK costs 1.5 x RUFF and WHINE 2.4 x with two drives, 0.8 x and 1.3 x with one. On the master BARK and WHINE always run one drive; `WF_NEAR` (160,000) and `WF_NEAR_N` in `wf_fx.h` set when Woof steps down by itself (0.14: on every position; a model still near it passes through). 0.14: WHINE's loop at 1x (`-DWF_WHINE_2X` builds the old one, for comparisons): one WHINE chain 0.8 x RUFF's two on the host.
- LOW CUT (0.5) clearly audible on every model; HIGH CUT (0.6) loading at OFF and rolling the highs back turning left.
- The dogs (0.11): the hand-overs read as one dog changing; the screen stays smooth while playing (the rage adds at most 343 lines a frame to the waveform's ~420 bars, the growl 283, the bark 227); the moves read at this size; the mouth feels right against what's played (its 11 positions span -36 .. -6 dBFS of the input's peak, `LO_DB` / `HI_DB` in `dog_gen.py`; frames of 100 ms, up 5 / down 2 positions a frame, `DOG_*` in `wf_screen.c`).
