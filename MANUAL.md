# Woof

*Overdrive, distortion and fuzz, from a little grit to howling woof madness.*

## What is this?

Woof is a drive effect. It turns your sound up into something that can't take it, a tape, a valve, an amp, a fuzz pedal or a number with too few bits, and the sound breaks up. How it breaks up is the model you pick: seven of them, from warm and soft to torn and digital.

**How it works.** Each model has its own clipping curve, the shape that squashes the sound once it's too loud, and its own EQ before and after it. DRIVE sets how hard the sound hits the curve. Woof keeps the level steady while you turn DRIVE up, so DRIVE changes the grit, not the volume. RUFF is the exception: tape gets louder as it's pushed.

After the model come MIX, against your dry sound, then LOW CUT, HIGH CUT, a compressor and the output level, on everything.

## Quick start

1. **Load it.** Shift + T3, pick **WOOF** as the effect on a synth, the drums or the master, and play. It starts as RUFF, DRIVE 50 %, TONE 50 %, MIX 100 %.
2. **Pick a model.** Turn blue: RUFF, GROWL, BARK, SNARL, HOWL, WHINE and BITE (see *The models*).
3. **Set the grit.** Turn green for DRIVE and white for TONE. The level stays put as DRIVE goes up.
4. **Shape what comes out.** Hold Shift, or tap it to keep it on, for LOW CUT, HIGH CUT, COMP and LEVEL (see *The Shift row*).
5. **Compare.** Push orange for BYPASS and hear your sound without Woof. Push again to bring it back.

| | blue | green | white | orange |
|---|---|---|---|---|
| Turn | Model | Drive | Tone | Mix |
| Shift + turn | Low cut | High cut | Comp | Level |
| Push | – | – | – | Bypass |

## The knobs

| Encoder | Turn | Shift + turn | Push |
|---|---|---|---|
| blue | MODEL: RUFF, GROWL, BARK, SNARL, HOWL, WHINE, BITE | LOW CUT | – |
| green | DRIVE, 0 to 100 % | HIGH CUT | – |
| white | TONE, 0 to 100 % (BITE: OP) | COMP | – |
| orange | MIX, 0 to 100 % | LEVEL | BYPASS |

- **MODEL** turns round: past BITE comes RUFF again.
- **DRIVE** is how hard the sound hits the model. What it does at the top depends on the model (see *The models*).
- **TONE** is each model's own tone control. On BITE the white knob is **OP** instead (see *WHINE and BITE*).
- **MIX** is Woof against your dry sound. At 100 % you hear only Woof.

**Shift:** hold it, or tap it to keep the Shift row on until you tap it again. Leaving the page turns it off. The push still works while it's on.

## The models

| Model | What it is | TONE |
|---|---|---|
| **RUFF** | Tape. Bright and dense, the highs hit it first and the lows bump at 100 Hz. Pushed harder it gets louder. | Dark to bright, around 1 kHz |
| **GROWL** | A valve. Soft and uneven clipping that sags under hard hits, rolled off over 5.5 kHz. | Dark to bright, around 1 kHz |
| **BARK** | An amp: two gain stages into a speaker, with a thump at 110 Hz. | Presence at 2.4 kHz, and the speaker opens from 4 to 8 kHz |
| **SNARL** | Distortion. Hard clipping, like an op-amp pedal. | A low-pass from 500 Hz to 12 kHz |
| **HOWL** | Fuzz. Huge gain with the mids scooped out. It sputters as notes fade. | From the lows to the highs |
| **WHINE** | Feedback: it rings, ducks and chokes on itself, into a wavefolder and a torn speaker. | Where the whine sits |
| **BITE** | Bits: dropped, wrapped and scrambled. | OP: AND, XOR or OR |

## WHINE and BITE

**WHINE** flattens the dynamics first, so whatever you play hits it at the same level. Then a feedback loop rings at two resonant modes, like a speaker breaking up. The mode your playing feeds most wins and whines. The loop ducks under each hit and swells back as it fades. When it runs away, it chokes itself and lets go. A wavefolder and a torn speaker cone come after it. The lows you put in come back clean underneath.

- **TONE** tunes the whine, from 104 to 860 Hz. It sweeps like a resonant filter.
- **DRIVE** turns up the feedback and the resonance.
- About a second after you stop playing, WHINE goes quiet.

**BITE** treats the sound as a 16-bit number and breaks it. DRIVE drops the low bits, from about 4 up to 13 of them, and past 80 % it turns the number up until it wraps round from loud to quiet.

The white knob is **OP**. It mixes the sound with scrambled pieces of itself through a logic operator: the first third of the knob is **AND**, the middle **XOR**, the last **OR**. How far into its third the knob is sets how much. The screen shows the operator and that amount, for example XOR 71%.

- **AND** clears bits wherever the piece has a 0.
- **XOR** flips bits wherever the piece has a 1.
- **OR** sets bits wherever the piece has a 1.

The pieces get longer as DRIVE goes up, from 2 samples to about 6 milliseconds.

## The Shift row

Hold or tap Shift.

- **LOW CUT** takes out the lows: OFF, then 20, 30, 40, 60, 80, 100, 150, 200, 300, 400 and 600 Hz, turning right.
- **HIGH CUT** takes out the highs. It goes the other way: OFF is all the way right, and turning left rolls the highs back through 16k, 12k, 10k, 8k, 6k, 5k, 4k, 3k, 2k, 1.5k and 1k.
- **COMP** squeezes what comes out. Turned up, it acts on more of the sound and harder, and makes up most of the level it takes.
- **LEVEL** is the output, from -24 to +12 dB. It starts at 0 dB.

All four come after the model and MIX, on the dry and the Woof sound together. The cuts are 12 dB per octave.

## The screen

Pippi, the dog, barks your sound into a speech bubble as it plays: what comes out in bright blue, what goes in dimmer behind it. It's scaled to fill the bubble, so you see the shape, not the level.

**BYPASS** at the top lights up while orange's push has Woof bypassed. The switch is smooth, with no click.

When the effect is switched off on the OP-1, the screen says FX OFF.

## Where this comes from

Engineers have long driven **tape** hard on purpose. It rounds off the peaks and packs the sound denser.

Guitar amps of the 1950s were never meant to distort. Players turned them up anyway, and the **valves** rounded the wave off, softly and unevenly. Some went further: Link Wray punched holes in his amp's speaker for "Rumble" (1958), and Dave Davies of the Kinks slashed his with a razor blade for "You Really Got Me" (1964).

**Fuzz** started as a fault. A broken channel in a Nashville studio's mixing desk fuzzed Grady Martin's solo on Marty Robbins' "Don't Worry" (1961). Gibson's Maestro Fuzz-Tone made the fault into a pedal in 1962, and "(I Can't Get No) Satisfaction" made it famous in 1965. Later **distortion** pedals clipped the sound hard with op-amps and diodes, the ProCo RAT among them. Guitarists from Pete Townshend to Jimi Hendrix held the guitar up to the amp until it sang back: **feedback**.

Digital sound breaks differently: too few bits, a number that wraps round, data read in the wrong order. Plug-ins like Ohm Force's Ohmicide and Sonic Charge's Permut8 turned those mistakes into instruments, and they're the inspiration for WHINE and BITE.

Woof's models are named for a dog's voice, from a gentle RUFF to a BITE.

## Good to know

- Woof needs hundekraft 3.3.1 or newer.
- On the master it works in stereo, each side through its own Woof.
- DRIVE changes the grit, not the level, except on RUFF. Set the output with LEVEL.
- BYPASS isn't saved: a sound always loads with Woof on.
- While BYPASS is on, Woof does no work at all. Pushing it again starts Woof fresh, fading in from your dry sound.
- When nothing plays, Woof rests: about a second after the last sound dies away it does almost no work, until you play, turn a knob or push BYPASS.
- If the OP-1 ever runs short of time for Woof, it passes your sound through and lights BYPASS rather than stopping.
