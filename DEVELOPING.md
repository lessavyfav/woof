# Developing Woof

A stereo drive FX for hundekraft on the original OP-1 (R246). Plugin id `woof`, file `woof.knl`. The user manual is [MANUAL.md](MANUAL.md); its page and PDF are built in `manual/`. The latest build is committed at the repository's root as `woof.knl`, replaced with each release.

Status: **0.25** released (Drive full set, GitHub v0.25; `build/0.25/`; 93,068 B, sha f4d5b941; timing `cpu/` 93,780 B, f4355f48): WHINE's fold bare and its loop at 2 modes (`WF_WHINE_ADAA_FOLD` and `WF_WHINE_3MODES` build 0.24's), its L1 tables only the two curves. **0.24** local test build (`build/0.24/`; 93,104 B, sha d1f72011; timing `cpu/` 93,816 B, 4fe13333): WHINE's loop diode bare (`WF_WHINE_ADAA_DIODE` builds the old one) and WHINE's tables in L1 on a track (`WF_NO_L1TAB` leaves them out); probe `probe/` 111,640 B, 84f659bb, with `combo` (COMP 80: bare fold + 2 modes). **0.23** local test build (`build/0.23/`; 93,560 B, sha 42005254; no gate `nogate/` 93,300 B, d2e79a68; timing `cpu/` 94,276 B, 7f79209f): the light path for held and resting blocks, bit- and pixel-exact against 0.22. **0.22** local test build (`build/0.22/`; 91,952 B, sha af72aa14; BYPASS only, no gate: `nogate/` 91,660 B, 0a5c5283; timing `cpu/` 92,668 B, d0afde19): BYPASS asleep after its fade, BYPASS cleared at init, WHINE's soft gate (`WF_NO_WGATE` leaves it out). **0.21** local test build (`build/0.21/`; 91,352 B, sha 83e54e8d; timing 92,316 B, c48f5cc7, with the frame cost): the chains in kennel's L1 pool (`op1_l1_claim_state`), exact (`test/l1_emu.c`). **0.20** local test build (`build/0.20/`; 91,520 B, sha 7c76b5c0; timing 92,156 B, 61ba6f0d): the rest, an exact skip of blocks once a position is at rest under a constant input (`woof.c`, `test/rest_test.c`: with and without `-DWF_NO_REST`, 14 runs identical). **0.19** local test build (89,828 B, sha d352358f): `whine()` always inlined (WHINE's sample loop an LSETUP, no call a sample) and `mq15`'s high half a 16 x 16 multiply (`mul16`, asm; 32-bit multiplies in wf_dsp.o 274 -> 140), bit-exact; timing build `build/cpu/woof.knl` (90,452 B, cc3d4ce5), probe build `build/probe/woof.knl` (107,360 B, 2677a6f8). **0.18** local test build (90,076 B, sha 792e47e4): block-rate divisions remembered (`param_q15`, COMP's slope, `pos % 3` unsigned), bit- and pixel-exact against 0.17; with the woofcpu timing build (below). **0.17** test build on Drive (knl only) (89,488 B, sha 35ea171f): the speed pass, bit- and pixel-exact against 0.16 (`test/speed_sum.c`, `test/rast_sum.c`). **0.16** released, Drive full set and GitHub v0.16 (Tim: "works on the OP-1") (79,576 B, sha 6c4aa51e...): dim text at 65 % (`D_LGREY` 72 72 7A, `D_ORANGE` A6 3B 24; `C_LEAK` stays). **0.15** on Drive, full set, released on GitHub (v0.15, Latest) (79,576 B, sha 063b17ab...): the screen holds still while the effect is off. Tim on 0.14: "it is working in all places". **0.14**: WHINE a third lighter (its loop at 1x), the safety net on every track. **0.13**: Pippi lip-syncs, the level picking the drawing under DRIVE's dog. **0.12**: lighter on the master, where 0.11's BARK and WHINE were muted (too slow). **0.11** released (GitHub v0.11): Tim's three dogs by DRIVE (growl to a third, bark to 80 %, rage above), each madder across its range and handed over through 6 in-betweens, each mouth moving through 11 positions with the input's level a frame (0.1 s) at a time, the growl's and rage's own moves cycling while they sound; the bubble moved right. 0.10: thirds, straight cuts; 0.9: the bark alone, retraced; 0.8 used his tool's trace; 0.7 had 6 positions and a 5 % bigger dog. **0.6** is the first public release (48,204 B, sha e381441e...). 0.4 tried on the OP-1 ("works well", but LOW CUT did nothing: 0.5 moved it after the drive); 0.6 turns HIGH CUT round (1k fully left .. OFF fully right: turning left rolls the highs back, as LOW CUT turning right rolls the lows). 0.5 and 0.6 not yet tried on the OP-1. Next: Tim's try of the three dogs on the OP-1.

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
| `test/speed_sum.c`, `rast_sum.c` | Speed work's proofs (0.17): the sound's checksum per model over a sweep (track and master), and every frame's pixels in 15 scenes through the harness's stand-in rasterizer, with the drawing calls a frame. Build each against the old sources and the new and diff |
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

### woofcpu, the timing build (2026-12-13)

Woof with a CPU readout, as Chop And Punch's barcpu. `woofcpu/woofcpu.c` and `woofcpu/wfcpu_screen.c` define `WF_CPU` and include `woof.c` and `wf_screen.c`; since 2026-12-13 it has Woof's own id, file and symbols (`woof` / `woof.knl` / `FX_woof`, `SCREEN_woof`; Tim: "let the cpu versions have the same name as the plugin so hundekraft just treats them as a version"), so it replaces Woof and shares its saved words. It's packed to `build/cpu/woof.knl`, apart from the normal one. `run()` reads `CYCLES` from its first line to its last, the whole call kennel times, every block, for the shown position. The header shows two numbers in thousands beside "woof": the peak of the last 256 blocks (~0.4 s), then the peak since a word, BYPASS or the position changed. The step-down guard works as in Woof, so a model it has stepped down shows its stepped-down cost.

- **Packing:** copy `woof/*` then `woofcpu/*` (its `plugin.json`, Woof's with the two wrapper sources, over Woof's) into `$K/synth_sdk/plugins/woof/`, pack it to `build/cpu/woof.knl`, and delete the copy. 0.19: 90,452 B, sha256 cc3d4ce5, the same seven imports (0.18's ba3e6538 in `build/old/woof-cpu-0.18.knl`). 0.19: only the since-change peak restarts on a change (under Heaven's Gates' modulation the 0.4 s window kept restarting: "0K"). The earlier `woofcpu`-id builds (0.17 18fa53a9, 0.18 ca382cc3) are in `build/old/`. Without `WF_CPU` the source packs `woof.knl` byte for byte as it did before the flag.
- **Frame cost (0.21, dropped at 0.22):** 0.21 showed a third number, a frame's cycles (the least of 32 frames). On the OP-1 every frame is longer than an audio block, so the audio always counted too (Tim's photo, 0.21 timing build: "S1452"); 0.22 takes it out. From 0.22 the timing and no-gate builds carry their own version, "0.22 cpu" and "0.22 nogate" (plugin.json's version is free text), so the OP-1 shows which one is loaded.
- **Screen:** `build/woofcpu-readout.png` (preview with a stand-in clock): "woof 177k 177k" fits before BYPASS.
- **Big clears (checked 2026-12-13):** none worth spreading. A model change clears `ring` (512 int16, 1 KB) in the render, 2 KB on the master's two chains: 1,024 stores, a thirteenth of Chop And Punch's 12,953 (its 211k block). `fx_init` zeroes `wf_state` (1,600 B) once per chain, outside the render calls. The readout's since-change peak includes the model change's block.

### The probe build (0.19, 2026-12-13)

For timing WHINE's cost on the OP-1 before any sound changes (Tim: FX 25 % of the block with WHINE on a track). The timing build plus `WF_PROBE` (`woofprobe/`: `woofprobe.c`, `wfprobe_dsp.c`, `wfprobe_screen.c` and its `plugin.json`, Woof's id). COMP's tens pick WHINE's variant and COMP itself is off; the header adds the variant's name after the two numbers. 0-19 `full` (0.19 as it ships), 20 `fold` (the fold without ADAA), 30 `diode` (the loop's diode stage without ADAA), 40 `2mode` (the loop's 2 lowest modes), 50 `1res` (TONE's resonance, its first filter), 60 `lite` (all four), 70 `twice` (on a track, every other block: the block again on a copy of the state and input, thrown away; minus `full`, a warm-cache pass), 80-100 `full`. Variants are compile-time copies of the WHINE loop (`wf_loop`'s `pv`), so `full` is the shipping code. On the host `full` and `twice` hash as the normal build and the others differ. Packing: `woof/*`, then `woofcpu/*`, then `woofprobe/*` into `plugins/woof/`. Screen: `build/woofprobe-readout.png`.

- **0.23 probe** (`build/0.23/probe/woof.knl`, "0.23 probe", 111,716 B, sha 435abebc; packing `woof/*`, `woofcpu/*`, `woofprobe/*` as before). For Tim's release hundekraft, which has no cache counters. The header reads the last 256 blocks' **average and peak** (`wf_cpu_avg`, `wf_cpu_now`), then the variant. `twice` (COMP 70) shows `w` and its warm pass alone, averaged (`wf_cpu_warm`): its copy of the state and input now sits in L1 right after the state (a track claims 2 x 1,600 + 128 B, the state still 1,600), so it runs as the first pass does, and its time is taken out of the block's count and the step-down's (`probe_extra`). Kennel's strikes reset under budget, so the doubled blocks (every other one) can't mute Woof, but they can crackle in a heavy setup. Full minus w: the cache misses; w: the math. Host: `full` and `twice` match the normal build on every model, track and master, with and without the L1 emulation; `fold` differs only on WHINE. The other 0.23 builds pack byte for byte as before.
- **Measured (0.23 probe, Tim's photos, WHINE on a track, DRIVE 93 %; k cycles, average / peak):** full 129 / 135, diode 123 / 129, twice's real block 130 / 139-142 and its warm pass 92. Math ~92k, memory and the call's bookkeeping ~38k. Tim by ear: diode good; lite "lacks honk and bottom end".
- **0.24 probe** (`build/0.24/probe/woof.knl`, "0.24 probe", 111,640 B, sha 84f659bb; Tim: "Try fold + 2mode"). `full` is now 0.24's WHINE (bare diode, tables in L1). New `combo` at COMP 80-89 (`pv` 8: the fold without ADAA and the loop's 2 lowest modes; `PV_BARE_FOLD` and `PV_MODES` take 8, 1res not). The probe now claims and fills the L1 tables as the normal build does, so twice's copy and input are back in SDRAM (`warm_sd`, `win_sd`): its `w` isn't comparable with 0.23's. Static guess for combo: ~6k (fold) + ~7k (a mode) off the math. Host: COMP 0 and COMP 70 hash as the normal 0.24 on every model, track and master, plain and under `l1_emu.c`; COMP 80 differs only on WHINE. 0.24 and its timing build re-pack byte for byte.
- **Measured (0.24 probe, Tim, WHINE on a track, k cycles, average / peak):** full (0.24) 118 / 126, combo 104 / 109. Tim: "I'm cool with the sound". Baked in at 0.25.

### The rest (0.20, 2026-12-13)

Tim: Woof on the master read 18 % of the block with nothing playing (photo 12). The render costs the same whatever comes in, so `run()` skips blocks once a position is at rest. The input has to be constant (every sample the same on both sides: silence, or a DC offset). Every 8th such block, the state is copied before rendering. If afterwards every value is as it was (`at_rest`) except the five ring positions (ui, di, dri, ri, wdi), every ring holds one value throughout, and the output was one value, that block is the rest. From then on, while the input value, the decoded `wf_params` and the path (passed through / one drive / two / track) stay the same, a block only moves the ring positions as that block did, and puts out its constant.
- `env2` (the slow envelope, read only by WHINE) is left out of the comparison for the other models, and a skipped block steps it as a rendered one does (`wf_env2_step`, shared with `wf_render_x`).
- On the host every model rests about 0.9-1.4 s after a tail (`env` is the last to settle).
- WHINE often doesn't rest. Its gate's fade (`*st -= (*st >> 3) + sign`) takes -1 to +1, and the third mode's filter keeps a limit cycle around -90 dB. A rounding-toward-zero fade would let it rest, but that changes the sound by an LSB, so it's not done.
- Proof: `test/rest_test.c` (silence, tails, turns and pushes in the silence, a DC offset, a click, a model change; track and master, every model) hashes identically with and without `-DWF_NO_REST`, while skipping 1,836-16,492 of 20,901 blocks. speed_sum and rast_sum are identical too.

### BYPASS asleep, WHINE's soft gate (0.22, 2026-12-13)

- **Photo 9 (BYPASS lit, Tim hadn't pushed):** it was the 0.18 timing build. "0K" was that build's restart on every word change (fixed in 0.19), and with Heaven's Gates moving DRIVE every block, 139k was the block's own cost, a full render. So it wasn't Woof's step-down (that passes through at ~2k) or kennel's mute (that stops calling Woof, and the screen would show "fx off"). What lit BYPASS was `op1_fx_page[pos][3]`, which only an encoder push flips (dispatcher.c), shared by every FX on the position and never cleared: Bitsy's orange push latches the same flag. 0.22's `fx_init` clears it.
- **BYPASS asleep (Tim: "Bypass should stop the signal and all the math"):** once BYPASS's 12 ms fade has reached the input on every chain of the position (`byp` 4096), `run()` renders nothing: the input goes out as it came, the rest is reset. Letting go `wf_init`s the chains with `byp` 4096, so they fade in from the input over 12 ms, fresh. Not bit-exact with 0.21 after a release by design; while held the output is the input exactly, as before. Host: 8 renders in 150 held blocks (0.21: 150), the release's largest sample step on par with 0.21's on every model, track and master. The scope, dog and meter follow the input while asleep.
- **WHINE's soft gate (`WF_NO_WGATE` leaves it out):** the soft part is the gate that was there (the loop's gain from the slow envelope, -30 dB down to nothing at -42 dB, ~0.4 s, back at once with sound). Shut, its fade left the loop's 3 modes and TONE's 2 resonances in a limit cycle of a few LSBs, so WHINE never rested; now all ten go to 0 once all are under 4 LSB (the subs untouched). And the rest leaves `env2` out for WHINE once the gate is shut at both ends of a block (`wf_whine_shut`, exact: rest_test identical with and without the rest). WHINE rests ~1.4-1.5 s after a tail in 17 of 18 settings (0.21: 3 of 18, after 3.8 s). The output differs from 0.21 only from 1.42 s after the sound stops, where only a 3-LSB residue (-78 dBFS) is left, by 4 LSB at most. The gate's own cost: a 10-value check per block while it's shut, ~40 cycles.
- **Proofs:** with BYPASS never pushed, speed_sum is identical to 0.21 with and without the gate; rast_sum identical; fx_test 99/99 both ways; rest_test and the L1 emulation identical as before, both ways.
- **Samples:** `build/0.22/samples/` (host renders, WHINE): `whine-tail-0.21.wav` / `whine-tail-0.22-gate.wav` (4 s of groove, 4 s of silence) and their difference x1000; `whine-bypass-0.21.wav` / `-0.22.wav` (BYPASS 1-3 s and 4-6 s).
- **Found, not changed (Tim's call):** on the master, WHINE's right chain never runs its envelope (the left runs the drive), so its gate is always shut and its sub layer is faded every block: the right's lows 0.5-0.9 dB down on a mono sine.

### WHINE: the bare fold and 2 modes (0.25, 2026-12-13)

- **Why:** the 0.24 probe on the OP-1 (WHINE on a track, k cycles, average / peak): 0.24 118 / 126, `combo` 104 / 109. Tim: "I'm cool with the sound".
- **What:** `PV_BARE_FOLD` and `PV_MODES` are now always on (the fold without ADAA, the loop's 2 lowest modes: TONE's and ~2.4x). `-DWF_WHINE_ADAA_FOLD` builds 0.24's fold, `-DWF_WHINE_3MODES` its 3 modes; with both it's 0.24 to the bit. The third mode's per-block coefficients are still worked out (a few cycles a block) and `fbl[2]`, `fbb[2]` stay 0, so the state is unchanged. Without ADAA on the fold, the L1 copy needs only the two curves: `wf_tab` is 2,056 B (was 5,136), a track's claim 3,656 B of the FX partition's 8,320.
- **Proofs:** pt.c (every model, track and master): 0.25 = the 0.24 probe's COMP 80, and with both flags = 0.24, plain and under `l1_emu.c`. speed_sum, rast_sum, rest_test: only WHINE's two lines change, gate on and off; with the tables, without them and plain host identical. fx_test 99/99 under the emulation, also with `WF_WHINE_2X`, `WF_WHINE_ADAA_FOLD`, `WF_WHINE_3MODES`, `WF_WHINE_ADAA_DIODE`. tabchk: 1,475 of 1,500 blocks on the L1 tables, 0 bad tags. .text 156 B smaller.
- **The rest:** in rest_test, WHINE on the master skips 10,588 blocks (0.24: 15,076): after the first tail, TONE's two resonance filters (`sv1`, `sv2`) keep a limit cycle that never reaches the output (peak 0), so the rest isn't found until BYPASS. That's chance, not 0.25: over 108 tails (DRIVE, TONE and the groove varied; 3,000 silent blocks each) 0.24 never rests on 11 tails on a track and 20 on the master, 0.25 on 9 and 18. Those limit cycles (here and the old third-mode one, "The rest" below) are a CPU cost in silence; ending them changes the sound by an LSB (Tim's call, like the gate's fade rounding).
- **Manual:** WHINE's paragraph said "three resonant modes"; "two" now in MANUAL.md, manual/make_page.py and manual/index.html (Tim: "Yes, update it"). At the release, Good to know also says BYPASS does no work while it's on and Woof rests while nothing plays (MANUAL.md, make_page.py, README); the PDF and screens remade (only `woof-whine.png` changed, the sound), and the README's `models.gif` and `banner.gif` (only WHINE's frames).

### WHINE: the bare diode and its tables in L1 (0.24, 2026-12-13)

- **Why:** the 0.23 probe on the OP-1 (WHINE on a track, DRIVE 93 %): ~130k a call, ~92k of it math on a warm cache, ~38k waiting on memory and the bookkeeping. Tim by ear: "diode sounds good"; 1res and lite not.
- **The diode:** WHINE's loop runs the diode curve bare, without ADAA (`PV_BARE_DIODE` always on; `-DWF_WHINE_ADAA_DIODE` builds 0.23's). Bit for bit the 0.23 probe's diode (COMP 30), which Tim heard; only WHINE changes (speed_sum, rast_sum, rest_test: WHINE's track and master lines). Measured on the probe: ~6k a block less playing.
- **The tables in L1:** what WHINE reads every sample, now the bare diode curve, the fold's curve and antiderivative and ADAA's reciprocal (`wf_tab`, 5,136 B with a tag), copied into the track's L1 claim right after the state (1,600 + 5,136 of the FX partition's 8,320; the master's 4,160 has no room, so the master reads them from the code as before). `claim()` claims the room, and fills it when the claim is fresh or the tag isn't this load's (`wf_tab_tag()`: the address of `wf_recip` mixed with a constant, so a reload at the same address can't use stale tables). `run_full()` sets `wf_tabs` per call (0 on the master or without L1). The curve functions take their tables as pointers (`fv_t`, `Fv_t`, `shape_t`; the old names wrap them with the code's), so the other models compile to the same constants.
- **Proofs:** speed_sum, rast_sum and rest_test identical with the tables (under `test/l1_emu.c`, which now also poisons the room after the state at every takeover and now and then without one) and without (`WF_NO_L1TAB`, and the host's no-pool stub), with and without the gate; fx_test 99/99 under the emulation (and with `WF_WHINE_2X`, `WF_WHINE_ADAA_DIODE`, `WF_NO_L1TAB`). Host: WHINE on a track reads the L1 tables in 1,475 of 1,500 blocks (the others: the emulated pool off). bfin: WHINE's sample loop 142 instructions either way, stack accesses 5 -> 6 (a pointer more); one more model's loop is now an LSETUP. Imports unchanged, no memcpy (`wf_tab_fill` copies through volatile).
- **The probe** left the tables out at first (its twice copy needed that room); the 0.24 probe has them (above). The timing build's fx_test fails 2 screen checks (the readout's text shifts the parse); 0.23's does too, so not new.
- **On the OP-1 (0.24 cpu, Tim):** WHINE playing on a track ~126k (0.4 s peak; 141k since the last change), against the 0.23 probe's 134-135k: ~9k lighter, the diode ~6k of it, the tables ~3k. BYPASS held 5k. The rest of the memory share is likely code.

### The light path (0.23, 2026-12-13)

- **Why:** Tim on the 0.22 timing build, BYPASS held: "it only goes down to 12k/13k" (0.21: 137k). So the sleep works, but asleep 0.22 still did almost no arithmetic for 12k. Most of that is likely cache misses: `run()` was 2,302 B of code (72 lines of 32 B) and the block reached a few dozen of them, plus data lines, each a cold SDRAM fetch (~200-350 cycles). Estimate, not measured.
- **What:** `run()` is now a short dispatcher (inlined into `stereo` / `mono`, 100 / 92 B). `light()` (noinline, 1,012 B) does the blocks with no drive: asleep (BYPASS held after its fade) and at rest (0.20's skip). `run_full()` (noinline) is 0.22's body. `light()` returns 0 and `run_full()` does the block when the Shift latch is on for the position, BYPASS was let go (`run_full()` wakes it), no rest is found, or the rest's key changed.
- **The rest's key** is recorded when the rest is found: BYPASS, the 8 words, and the knob ranges (R246's table at `0x01DE5C50 + 5*0x30`, 4 ranges, bfin only). Both inputs must be constant at the rest's values. Any change goes to `run_full()`, which checks as before.
- **The screen:** `light()` feeds the scope and the dog's level only while Woof's page was drawn in the last 0.4 s (`WF_AWAY`); `run_full()` feeds them whenever the position is shown. Coming back to the page, the first frame can show up to 23 ms of scope from before. The meter is always fed.
- **Proofs:** `light()` against `-DWF_NO_LIGHT`: speed_sum, rast_sum and rest_test (with and without the rest) identical, also under the L1 emulation, with and without the gate; fx_test 99/99; the BYPASS hold and release test identical. Host counts: `light()` does 292 of 300 held blocks (the other 8 are the fade), track and master; at rest it does every skipped block (WHINE: 688 of 2,000 silent blocks on a track, 744 on the master).
- **On the OP-1 (Tim: "improved!", `docs/photos/2026-12-13/woof-0.23-cpu-*.jpg`):** BYPASS held with sound 5-6k (0.22: 12-13k). BYPASS off, after the sound stops: 139-147k in the tail, then 9k at rest (the 0.4 s peak). Read BYPASS's state from its colour against MIX's in the same photo: dim is off.

### The L1 pool (0.21, 2026-12-13)

The hub's ask after the 0.20 rest: put the state in kennel's L1 pool (`op1_l1.h`, OP1_L1_API 2), master included. Each chain does ~185 loads and stores a sample, all to cached, write-through SDRAM (no allocate on a write miss). In L1 they take one cycle.
- `claim(pos)` in `woof.c` calls `op1_l1_claim_state(op1_l1_fx_part(pos), &chain[pos], n, n, &fresh)`: n is 1,600 B on a track (FX partition, 8,320 B), 3,200 B on the master (chain[2..3] as one block, MASTER partition, 4,160 B). No tables after the state (the master has no room for a curve; a track could take one curve and `wf_recip`, but `wf_dsp.c` reads its tables directly: a later step).
- `fx_init` and `run` claim first and use the pointer for that call only (`s0`, `s1 = s0 + 1`); 0 means `chain[]` itself. The rest's snapshots stay in SDRAM. The core copies in and out (`kn_l1.c`: at a takeover, the switch, a size change), so Woof never copies.
- An import older cores refuse (cores from 2026-10-30); 3.3.1 / 3.3.2 export it.
- Proof: `test/l1_emu.c` stands in a core that loses and retakes the partition on a pseudo-random schedule (pool off 1 call in 64, another plugin taking it 1 in 64) and fills the home with 0xA5 while it's away. Built with `-DWF_L1_EMU`, speed_sum, rast_sum and rest_test match 0.20's output and fx_test passes 99/99 (speed_sum: 36,302 claims, 1,120 copies in, 565 with the pool off). Ignoring the returned pointer crashes it, so the poison does catch a wrong pointer.
- Not measured yet: how much it saves on the OP-1 (the timing build shows it). The pool is the core's page 7 switch; with it off Woof runs as 0.20.

### Chop And Punch's speed lessons (docs/chopunch-speed-pass.md), checked 2026-12-13 (0.18)

Library calls by line: `bfin-elf-objdump -dlr` on `-g` objects; loops: `tapetricks/test/perf/loops.py`.

- **#2 number labels:** none of Woof's own. Its numbers go through the firmware's `sq_num` (an import, `uint32_t` in); `pct` scales with a shift.
- **#4 remember it:** the block-rate divisions were 4 `op1_fx_param_q15` (its range-table division), `pos %= 3` (`___modsi3`) and COMP's slope once a chain: 7 a master block (~1.3k cycles of 193k). Now `param_q15` keeps the word, the table's two ends and the answer per position and knob; COMP's slope is kept for its value; `pos` is divided unsigned (a multiply). 0 a steady block. `test/param_memo_test.py` runs the OP-1 branch on a stand-in table against `op1_fx_param_q15`, 20 million random words and table changes (dropping the table or the word from the key fails it). On the host the mock's `op1_fx_param_q15` has no division, so `param_q15` passes straight through there.
- **#5 calls in a sample loop:** found in 0.19 (0.18's check was wrong: it read the perf harness's object, where `whine()` was inlined). In the real `wf_dsp.o` GCC kept `whine()` a function, called once a sample, so WHINE's was the one sample loop without an `LSETUP`. 0.19 makes it `always_inline`: seven sample loops, WHINE's 143 instructions. Run loops.py on the object pack.py builds, not a rearranged copy.
- Left: the scope's two amplitude divisions a column (`wf_screen.c`, ~880 a frame on the GUI thread, not the audio budget). Exact with a per-frame threshold table and a short search; not done.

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

- WHINE's cost split: Tim's hundekraft is the release build (11 pages), so hundekraft's counters (test build page 8, i-stall / d-stall per class) aren't there and the L1 pool is always on; measure with Woof's probe ("twice") instead. d-stall high: WHINE's tables (curves + reciprocal, ~4 KB) into the pool on a track (exact; no room on the master). i-stall high: the code. Both small: the math, only a lighter WHINE helps.
- 0.23 cpu: the number with BYPASS held (0.22: 12-13k) and after the sound stops; the scope, dog and meter following the input with BYPASS held; Shift's latch and the knobs with BYPASS held.
- The latch's knob redirect (R246's detent size on FX knobs).
- CPU (0.12): every model on the master, the monitor's page 5 (clock screen, Shift + help, then T1). Kennel's limit is 193,000 cycles a block for the whole stereo call; on the host BARK costs 1.5 x RUFF and WHINE 2.4 x with two drives, 0.8 x and 1.3 x with one. On the master BARK and WHINE always run one drive; `WF_NEAR` (160,000) and `WF_NEAR_N` in `wf_fx.h` set when Woof steps down by itself (0.14: on every position; a model still near it passes through). 0.14: WHINE's loop at 1x (`-DWF_WHINE_2X` builds the old one, for comparisons): one WHINE chain 0.8 x RUFF's two on the host.
- LOW CUT (0.5) clearly audible on every model; HIGH CUT (0.6) loading at OFF and rolling the highs back turning left.
- The dogs (0.11): the hand-overs read as one dog changing; the screen stays smooth while playing (the rage adds at most 343 lines a frame to the waveform's ~420 bars, the growl 283, the bark 227); the moves read at this size; the mouth feels right against what's played (its 11 positions span -36 .. -6 dBFS of the input's peak, `LO_DB` / `HI_DB` in `dog_gen.py`; frames of 100 ms, up 5 / down 2 positions a frame, `DOG_*` in `wf_screen.c`).
