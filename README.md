<p align="center">
  <img src="media/banner.gif" alt="Woof, an overdrive, distortion and fuzz for the OP-1: its screen cutting through four features: pick a model (MODEL turning through all seven), turn up DRIVE (Pippi the dog going from a growl to a rage), Shift to shape (LOW CUT and HIGH CUT), and push to bypass" width="100%">
</p>

<p align="center">
  <a href="https://github.com/lessavyfav/woof/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/lessavyfav/woof?style=flat-square&label=release&color=698EFF"></a>
  <img alt="Original OP-1 with hundekraft 3.3.1 or newer" src="https://img.shields.io/badge/OP--1-hundekraft_3.3.1+-00ED95?style=flat-square">
  <a href="LICENSE"><img alt="License: GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-E8E8EE?style=flat-square"></a>
</p>

<h3 align="center">Overdrive, distortion and fuzz for the original OP-1</h3>

<p align="center">
  Pick <b>WOOF</b> as the effect and break your sound up seven ways:<br>
  tape, valve, amp, distortion, fuzz, a feedback loop that whines and chokes,<br>
  and a bit mangler. From a little grit to howling woof madness.
</p>

<p align="center">
  An effect plugin by <a href="https://github.com/lessavyfav">lessavyfav</a>, an original design.<br>
  For the original OP-1 with <a href="https://hundekraft.github.io/op1-workshop/">hundekraft</a> 3.3.1 or newer.
</p>

<p align="center">
  <a href="https://github.com/lessavyfav/woof/releases/latest/download/woof.knl"><img alt="Download woof.knl" src="https://img.shields.io/badge/download-woof.knl-FF5B37?style=for-the-badge"></a>
  &nbsp;
  <a href="https://github.com/lessavyfav/woof/releases/latest/download/woof-manual.pdf"><img alt="Download the manual (PDF)" src="https://img.shields.io/badge/manual-PDF-698EFF?style=for-the-badge"></a>
</p>

<br>

<table>
  <tr>
    <td width="50%" valign="top">
      <img src="media/models.gif" alt="MODEL turned through the seven models, the wave in Pippi's speech bubble changing with each">
      <p><b>Pick a model.</b> Blue turns through RUFF (tape), GROWL (valve), BARK (amp), SNARL (distortion), HOWL (fuzz), WHINE (feedback) and BITE (bits).</p>
    </td>
    <td width="50%" valign="top">
      <img src="media/drive.gif" alt="SNARL with DRIVE turned from 0 to 100 %: the wave clips flatter and flatter, Pippi barking it">
      <p><b>Turn up the grit.</b> Green is DRIVE. Woof keeps the level steady as it goes up, so DRIVE changes the grit, not the volume. White is each model's TONE.</p>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <img src="manual/img/woof-shift.png" alt="Shift held: LOW CUT 80 HZ, HIGH CUT 12K, COMP 40 %, LEVEL 0 DB">
      <p><b>Shape what comes out.</b> Hold or tap Shift for LOW CUT, HIGH CUT, COMP and LEVEL, all after the drive.</p>
    </td>
    <td width="50%" valign="top">
      <img src="manual/img/woof-bite.png" alt="BITE at 90 %: the white knob reads OP, XOR 71%">
      <p><b>Break the bits.</b> On BITE, white picks a logic operator, AND, XOR or OR, and how much of it.</p>
    </td>
  </tr>
</table>

## Install

1. Download [`woof.knl`](https://github.com/lessavyfav/woof/releases/latest/download/woof.knl) (the latest build is also in this repo: [`woof.knl`](woof.knl)).
2. In the [hundekraft workshop](https://hundekraft.github.io/op1-workshop/), add it under **Your plugins**, press **Review changes** and send it to the OP-1. Then press **T1** on the OP-1.
3. On a synth or drum sound, press Shift + **T3** and pick **WOOF**, or pick it as the master effect. It starts as RUFF at DRIVE 50 %.

It needs an original OP-1 running hundekraft 3.3.1 or newer.

## The knobs

| | 🔵 blue | 🟢 green | ⚪ white | 🟠 orange |
|---|---|---|---|---|
| **Turn** | Model | Drive | Tone | Mix |
| **Shift + turn** | Low cut | High cut | Comp | Level |
| **Push** | | | | Bypass |

Shift works held, or tap it to keep the Shift row on until you tap it again.

## The models

| Model | What it is | TONE |
|---|---|---|
| **RUFF** | Tape: bright and dense, louder as it's pushed | Dark to bright |
| **GROWL** | A valve: soft, uneven, sagging | Dark to bright |
| **BARK** | An amp: two gain stages into a speaker | Presence |
| **SNARL** | Distortion: hard clipping | A low-pass, 500 Hz to 12 kHz |
| **HOWL** | Fuzz: huge gain, scooped mids, sputters | Lows to highs |
| **WHINE** | Feedback: rings, ducks and chokes on itself, into a wavefolder and a torn speaker | Where the whine sits, 104 to 860 Hz |
| **BITE** | Bits: dropped, wrapped and scrambled | OP: AND, XOR or OR |

## Good to know

- **The order:** the model, then MIX against your dry sound, then LOW CUT, HIGH CUT, COMP and LEVEL on everything.
- **The cuts mirror each other:** LOW CUT starts OFF on the left and turning right takes out more lows; HIGH CUT starts OFF on the right and turning left rolls the highs back.
- **BYPASS** (orange's push) switches smoothly to your dry sound, and while it's on Woof does no work at all. It isn't saved with the sound. If the OP-1 ever runs short of time for Woof, it passes your sound through and lights BYPASS rather than stopping.
- **On the master** Woof works in stereo, each side through its own Woof.
- **Light on the OP-1:** when nothing plays, Woof rests. About a second after the last sound dies away it does almost no work, until you play, turn a knob or push BYPASS.

## More

- **The manual:** download [the PDF](https://github.com/lessavyfav/woof/releases/latest/download/woof-manual.pdf), and the same text is in [MANUAL.md](MANUAL.md), with where each kind of distortion comes from.
- **Building it, the tests and how it works:** [DEVELOPING.md](DEVELOPING.md).

## License

GPL-3.0-or-later with the OP-1 firmware permission (see [LICENSE](LICENSE) and [NOTICE](NOTICE)). By lessavyfav. Built on hundekraft's kennel SDK. Not affiliated with Teenage Engineering, hundekraft, Ohm Force or Sonic Charge.
