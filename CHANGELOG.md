# Changelog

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
