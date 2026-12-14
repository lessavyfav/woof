# Changelog

## 0.25 (2026-12-13)

- WHINE lighter again: its wavefolder uses the plain curve, and its feedback loop rings at its 2 lowest modes instead of 3 (the 0.24 probe's "combo"; Tim: "I'm cool with the sound"). On the OP-1 the probe measured ~104k cycles on average against 0.24's ~118k. Every other model sounds the same to the bit.
- Released with everything since 0.16: lighter on the OP-1, BYPASS doing no work while it's on, the rest while nothing plays, and WHINE's lighter loop. The manual and README say so.

## 0.24 (2026-12-13, local test build)

- WHINE lighter: the distortion inside its feedback loop uses the plain curve (the probe's "diode", Tim: "diode sounds good"), and on a track its lookup tables sit in the OP-1's fast on-chip memory. Every other model sounds the same to the bit.
- For trying: the probe build adds COMP 80, "combo": WHINE with the fold without ADAA and only the loop's 2 lowest modes. COMP 0 is 0.24's WHINE.

## 0.23 (2026-12-13, local test build)

- Lighter while BYPASS is held and while nothing plays: those blocks take a short path through far less of Woof's code. The sound and the screen are the same to the bit and the pixel.
- For measuring: the probe build shows the average and the peak of the last 0.4 s, and its twice setting times a second, warm pass of WHINE alone.

## 0.22 (2026-12-13, local test build)

- BYPASS stops Woof altogether: once its fade to the dry sound is done, Woof does no work at all. Letting go starts the effect fresh and fades it back in.
- BYPASS starts off when Woof is loaded, even if another effect on that track left its orange push on.
- WHINE has a soft gate: the last faint hum of its loop (about -78 dB) goes quiet after a tail, so WHINE costs next to nothing about 1.5 s after the sound stops.

## 0.21 (2026-12-13, local test build)

- Lighter on every track and on the master, the sound the same to the bit: Woof works in the OP-1's fast on-chip memory (hundekraft's L1 pool) instead of the main memory.

## 0.20 (2026-12-13, local test build)

- Nearly free when nothing plays: about a second after the sound stops (once every tail has died away), Woof stops working until something plays, a knob turns or BYPASS is pushed. The sound is the same to the bit.

## 0.19 (2026-12-13, test build, not yet on the OP-1)

- WHINE lighter on the OP-1, the sound the same to the bit: its loop is no longer a function call every sample, and the drive's multiplies take one cycle where they took three (every model).
- For measuring: the timing build's first number now keeps counting while a value is modulated, and a probe build times WHINE's lighter variants.

## 0.18 (2026-12-13, test build, not yet on the OP-1)

- A little lighter again, the sound and the screen the same to the bit and the pixel: the knobs' and COMP's divisions run only when they move, not every block.
- For measuring: a timing build, woofcpu, shows the cycles each block takes beside the name.

## 0.17 (2026-12-13, test build)

- Lighter on the OP-1, the sound and the screen the same to the bit and the pixel (Tim: an efficiency pass on every plugin). The screen makes 22 to 51 % fewer drawing calls a frame: the waveform skips the input's bars that the output's cover and draws equal neighbours as one bar, without hundreds of divisions a frame; Pippi's lines skip clipping when they're inside the corner. The shaping curve is built into each model's loop instead of called two to four times a sample.

## 0.16 (2026-12-02)

- Dim text is brighter, 65 % of its bright colour (Tim, from Heaven's Gates on the OP-1: the old dims were too dark to read): BYPASS when off, and `<push`.

## 0.15 (2026-12-02)

- With the effect switched off, the screen holds still: Pippi and the waveform's scale stopped cycling (Tim: the dog kept moving a bit under FX OFF).
- The manual and README say what happens if the OP-1 runs short of time (Woof passes the sound through, BYPASS lit); their screens redrawn.

## 0.14 (2026-12-02)

- WHINE is about a third lighter: its feedback loop runs once a sample (it ran twice, at 2x), its modes tuned to the same pitches, its input delayed to stay with the dry sound, its level re-matched (Tim: 0.13's WHINE was muted on a busy drum track; he approved the sound from clips). A little less fizz over 4.5 kHz, more grit on high notes.
- The safety net on every track: a model that comes near the OP-1's limit passes the sound through (BYPASS lights) instead of being muted.

## 0.13 (2026-12-02)

- Pippi lip-syncs (Tim): DRIVE picks the top dog, the one you see when it's loud; quieter, the dogs below it, and the growl when it's quiet. As a note fades, the rage shuts its mouth through a frame of the bark into the growl, and the next hit opens it the same way. One drawing a frame (0.1 s), the first step of a rise at once.

## 0.12 (2026-12-02)

- On the master, BARK and WHINE were too slow for the OP-1 and were muted (Tim). There they now run the drive once, on both sides' mix; each side keeps its own dry sound, cuts, COMP and LEVEL.
- Woof times itself on the master: a model that comes near the OP-1's limit goes to one drive, and if even that is too slow it passes the sound through (BYPASS lights) instead of being muted.
- Faster everywhere, the sound the same: its Q15 multiplies in single-cycle halves, a loop for each model, WHINE's modes scaled once a block.

## 0.11 (2026-12-02)

- The rage, the extreme one, from 80 % DRIVE (Tim); the growl still hands over to the bark at a third.
- Each dog gets madder across its range: at the start its mouth opens less, at the end more, never quite shut (Tim: a spectrum, not three).
- Hand-overs: 5 % either side of each change, DRIVE steps through 6 in-betweens, the first dog's parts moving toward the next one's pose, then the next dog, posed as it, moving into its own (Tim: "as if the animator had also animated the pose transitions"); the rage's tongue grows out of the jaw and its spit waits; the bubble's tail slides across. Each part's move is fitted between the drawings (`test/dog_gen.py`).
- The mouth follows the level more loosely (Tim: some chatter is fine): the level falls in 50 ms (100), any rise starts a frame at once (a jump of 3 did), closing up to 3 positions a frame (2).

## 0.10 (2026-12-02)

- Three dogs, increasingly mad, picked by DRIVE (Tim's drawings): the growl below 33 %, the bark, the rage above 66 %. The growl grinds its jaw side to side and gnashes, its lip twitching; the rage flaps its jaw wide open and shut, trembles, wags and lolls its tongue, and spits (Woof's blue) when it's loud. Their frames cycle every 0.1 s while they sound; the mouth still follows the input's level in 11 steps.
- All three the bark's size and place; the rage moved down so its ears sit with the others', and each dog's bubble tail points at its own mouth.
- Strokes across parts are blended on the OP-1 (a weight per point), so the tables stay small: 17 KB for the three.

## 0.9 (2026-12-02)

- The dog retraced from Tim's bitmap by our own tracer (`test/trace_dog.py`: 80 strokes, cleaner than his animation tool's 99), with his tool's parts, pivots and bark poses carried over (`test/dog_parts.py`). Strokes that cross parts stretch between them instead of breaking.
- The red shape inside the mouth, as Tim reads it: the top jaw's edge stays on the snout and keeps its angle; the jowl's inside edge stretches from the upper canine down to the lower one (before, it floated off when the jaw opened).

## 0.8 (2026-12-02)

- The dog's mouth has 11 positions (0.7: 6), Tim's growl, his peak bark and nine in-betweens, and moves through them a frame at a time: each frame holds 0.1 s and moves at most five positions up or two down, so a hit opens it half way at once and wide on the next frame, and it closes through the in-betweens (Tim: more in-between frames).
- The dog 5 % smaller from the canvas's bottom left, so its ear stays clear of the title (Tim); the bubble's tail follows the mouth.

## 0.7 (2026-12-02)

- Tim's dog on the canvas: his angry dog, drawn in 1 px lines (white, the mouth's inside in Woof's orange) in the left corner, its neck running off the bottom. Its mouth opens with how loud the input is, before the drive (Tim: the drive squashes the output's volume), in six steps from his growl to his peak bark: a louder one at once, a quieter one after 0.1 s, so it moves like drawn frames. The same dog on every model for now.
- The speech bubble moved right (x 131 .. 308) and its tail points at the dog's mouth.
- `test/dog_gen.py` makes the dog's tables (`woof/wf_dog.h`) from Tim's drawing and poses (`art/`).

## 0.6 (2026-12-01)

- HIGH CUT turns the other way (Tim): 1k fully left up to OFF fully right, so turning left rolls the highs back, the mirror of LOW CUT. OFF is still the default. Sounds saved with 0.1 to 0.5 load with HIGH CUT mirrored (OFF becomes 1k).
- README, MANUAL.md, the manual PDF, the README's banner and GIFs; the OP-1 font renderer copied in (`test/opfont_render.py`).

## 0.5 (2026-12-01)

- LOW CUT moved after the drive, next to HIGH CUT, and made two-pole (12 dB per octave), on the dry and the Woof sound together. Before, it was a single pole into the drive and the drive grew the lows back (Tim: it didn't seem to do anything).
- A test that LOW CUT and HIGH CUT take their band on every model.

## 0.4 (2026-12-01)

- BYPASS on orange's push (Tim); the FAT push is gone.
- WHINE's TONE reads 0 to 100 %, as the other models' do.

## 0.3 (2026-12-01)

- WHINE's TONE from 104 to 860 Hz (Tim: 860 Hz is the highest that's usable on the OP-1), its resonance rising with DRIVE, a little less at 75 %.

## 0.2 (2026-12-01)

- WHINE's TONE lower, 104 Hz to 1.6 kHz (0.1: 270 Hz to 2.2 kHz), its pitch less dominant, its resonance rising with DRIVE.

## 0.1 (2026-12-01)

- First build: seven models (RUFF tape, GROWL valve, BARK amp, SNARL distortion, HOWL fuzz, WHINE feedback, BITE bits), DRIVE level-matched, TONE, MIX; LOW CUT, HIGH CUT, COMP and LEVEL on Shift with the Shift latch; BYPASS on green's push and FAT (more lows into the drive) on white's; the waveform in a speech bubble; stereo on the master.
