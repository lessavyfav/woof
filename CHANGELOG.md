# Changelog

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
