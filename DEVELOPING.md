# Developing WOOF

A stereo drive FX for hundekraft on the original OP-1 (R246). Plugin id `woof`, file `woof.knl`. The user manual is [MANUAL.md](MANUAL.md); its page and PDF are built in `manual/`. The latest build is committed at the repository's root as `woof.knl`, replaced with each release.

Status: **0.6**, the first public release (48,204 B, sha e381441e...). 0.4 tried on the OP-1 ("works well", but LOW CUT did nothing: 0.5 moved it after the drive); 0.6 turns HIGH CUT round (1k fully left .. OFF fully right: turning left rolls the highs back, as LOW CUT turning right rolls the lows). 0.5 and 0.6 not yet tried on the OP-1. Next: a dog drawn for the canvas, with the speech bubble and its waveform.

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
| `woof/wf_screen.c` | Header, row, the speech bubble with the live waveform, Shift latch, the master's `mem_sync` (from the trance gate FX), FX OFF |
| `woof/wf_fx.h` | State shared by the FX and its screen |
| `test/fx_test.c` | Host tests (57 checks) |
| `test/preview.c`, `woof_render.py` | Screens in the OP-1 font (`preview <scene>[ <frame>]` prints a frame's lines and texts; the renderer draws them) |
| `test/opfont_render.py`, `opfont_svg.py` | The OP-1 font renderer, from Heaven's Gates |
| `test/readme_banner.py`, `readme_gifs.py` | The README's banner and GIFs (`media/`) |
| `test/mockup.py`, `template.py` | The first screen mockup; drawing templates for the canvas |
| `manual/make_page.py` | The manual's page and PDF, from the same text as MANUAL.md |
| `test/clips.c`, `alias.c` | Rendered clips and aliasing measurements |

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
```

The renderers read the OP-1's own font from your firmware (`content/display/opfont.svg` in the R246 image); it is never copied into this repository. `manual/make_page.py --font <opfont.svg> --pdf` renders the manual's screens and prints its PDF with Chrome.

## To check on the OP-1

- The latch's knob redirect (R246's detent size on FX knobs).
- CPU: about 4-7 % per position estimated; the master runs two chains.
- LOW CUT (0.5) clearly audible on every model; HIGH CUT (0.6) loading at OFF and rolling the highs back turning left.
