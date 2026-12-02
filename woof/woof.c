/* WOOF (menu name WOOF): an overdrive / distortion / fuzz for synth, drum and master (stereo on the master: each side
 * its own chain). The sound is wf_dsp.c; this is the FX around it.
 *   blue   MODEL  RUFF, GROWL, BARK, SNARL, HOWL, WHINE, BITE   Shift: LOW CUT  OFF, 20 .. 600 Hz (word 5, 12 steps)
 *          (OP1_FX_STEPS, wraps)
 *   green  DRIVE  0..100 %                                      Shift: HIGH CUT 1k .. 16k Hz, OFF (word 6, 12 steps;
 *                                                                  0.6: backwards from LOW CUT, Tim: turning left rolls the highs back)
 *   white  TONE   0..100 % (WHINE: where its                    Shift: COMP     0..100 % (word 7 bits 0..6)
 *          resonance sits; BITE: OP, AND / XOR / OR and how deep)
 *   orange MIX    0..100 %                                      Shift: LEVEL    -24..+12 dB (word 7 bits 8..14)
 *   orange push: BYPASS (OP1_PRESS_LATCH: op1_fx_page[pos][3] flips; not saved), 12 ms to the untouched input
 *   (0.1 .. 0.3 had BYPASS on green's push and FAT, word 7 bit 7, on white's; Tim at 0.3: BYPASS on red, no FAT push.
 *   wf_dsp.c keeps FAT, off; bit 7 of a sound saved then is ignored)
 * Blue (stepped) can't take a latch; green and white have no push.
 * The Shift latch (as Sketch+ and Heaven's Gates): a quick tap of Shift on the page latches the Shift row. An FX gets
 * no keys, so the screen (wf_screen.c) watches the Shift key for the tap, and while latched turns each page-1 turn
 * back and makes it a step of that knob's Shift value; render plays the page-1 words the latch froze meanwhile.
 * Copyright (C) 2026 the WOOF authors. GPL-3.0-or-later with the OP-1 firmware permission. */
#include "op1_plugin.h"
#include "wf_dsp.h"
#include "wf_fx.h"

wf_fx wf_st;
static wf_state chain[4];                /* 0 synth, 1 drum, 2 the master's left, 3 its right */

static void fx_init(int pos)
{
    pos %= 3;
    wf_init(&chain[pos]);
    if (pos == OP1_FX_MASTER) wf_init(&chain[3]);
}

static void decode(wf_params *pp, int pos, const int16_t *k)
{
    pp->model = wf_step(op1_fx_param_q15(k, 0), WF_MODELS);
    pp->drive = op1_fx_param_q15(k, 1);
    pp->tone = op1_fx_param_q15(k, 2);
    pp->mix = op1_fx_param_q15(k, 3);
    pp->lowcut = wf_step(k[5], WF_LOWCUTS);
    pp->highcut = wf_step(k[6], WF_HIGHCUTS);
    pp->comp = wf_comp_of(k[7]);
    pp->out = wf_level_of(k[7]);
    pp->fat = 0;
    pp->bypass = op1_fx_page[pos][3] != 0;
}

static void run(int pos, int16_t *l, int16_t *r, const int16_t *p)
{
    pos %= 3;
    op1_fx_wrap[pos][0] = WF_MODELS;                   /* MODEL turns round */
    const uint32_t b = wf_st.blocks[pos];
    const int16_t *k = p;
    int16_t frozen[8];
    if (wf_st.latch && wf_st.latch_pos == pos) {        /* latched: the page-1 words as the latch froze them */
        if (b - wf_st.drawn > WF_AWAY) wf_st.latch = 0;   /* the page was left: the latch lets go */
        else { for (int i = 0; i < 8; i++) frozen[i] = i < 4 ? wf_st.lw[i] : p[i]; k = frozen; }
    }
    wf_params pp;
    decode(&pp, pos, k);
    const int shown = pos == op1_fx_screen_pos() % 3;
    uint16_t wi = wf_st.sc_wi;
    if (shown) {
        for (int i = 0; i < WF_BLOCK; i += 2) wf_st.sc_in[(wi + i / 2) & (WF_SCOPE - 1)] = l[i];
        int32_t ip = 0;                                 /* the input's peak, both sides, before the drive: the dog's mouth */
        for (int i = 0; i < WF_BLOCK; i++) {
            int32_t a = l[i] < 0 ? -l[i] : l[i];
            if (r) { const int32_t c = r[i] < 0 ? -r[i] : r[i]; if (c > a) a = c; }
            if (a > ip) ip = a;
        }
        const int32_t fall = (wf_st.in_env * WF_ENV_REL) >> 15;
        wf_st.in_env = ip > fall ? ip : fall;
    }
    wf_render(&chain[pos], &pp, l);
    if (r) wf_render(&chain[3], &pp, r);
    int32_t pk = 0;
    for (int i = 0; i < WF_BLOCK; i++) {
        int32_t a = l[i] < 0 ? -l[i] : l[i];
        if (r) { const int32_t c = r[i] < 0 ? -r[i] : r[i]; if (c > a) a = c; }
        if (a > pk) pk = a;
    }
    if (shown) {
        for (int i = 0; i < WF_BLOCK; i += 2) wf_st.sc_out[(wi + i / 2) & (WF_SCOPE - 1)] = l[i];
        wf_st.sc_wi = (uint16_t)((wi + WF_BLOCK / 2) & (WF_SCOPE - 1));
    }
    volatile int16_t *m = op1_fx_meter(pos);           /* the level meter, as STUTTER feeds it */
    const int32_t mv = (*m * 0xfe00) >> 16;
    *m = (int16_t)(pk > mv ? pk : mv);
    wf_st.blocks[pos] = b + 1;
}

static void mono(int pos, int16_t *buf, const int16_t *p) { run(pos, buf, 0, p); }
static void stereo(int pos, int16_t *l, int16_t *r, const int16_t *p) { run(pos, l, r, p); }
const op1_fx_stereo_t FX_woof = {
    { fx_init, mono, { OP1_FX_STEPS(WF_MODELS), OP1_PRESS_NONE, OP1_PRESS_NONE, OP1_PRESS_LATCH } }, stereo };
