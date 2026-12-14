/* WOOF's sound (see wf_dsp.h). Fixed point throughout: samples Q15, filter states Q23 (sample << 8), the shaper's
 * input Q12 (1.0 = the model's knee), its antiderivative Q16 (finer, so ADAA's small differences don't hiss). Every
 * product is 16 x 16 or a 32 x 16 split into two of them (mq15), so the sample loop needs none of the Blackfin's slow
 * 64-bit or division routines.
 * Copyright (C) 2026 the WOOF authors. GPL-3.0-or-later with the OP-1 firmware permission. */
#include "wf_dsp.h"
#include "wf_tables.h"
#define WF_MATCH_ROWS (WF_MODELS + 3)                    /* the models (BITE's at XOR), then BITE bare, at AND, at OR */
#ifdef WF_CALIB
static const int16_t wf_match[WF_MATCH_ROWS][65] = { { 0 } };   /* test/calib.c measures the chain with the match at unity */
#else
#include "wf_match.h"
#endif

#ifdef WF_CALIB
int wf_calib_part = 0;   /* test/calib.c: 0 all of it, 1 without WHINE's sub layer, 2 the layer alone */
#endif
enum { C_TAPE, C_TUBE, C_DIODE, C_AMP1, C_AMP2, C_DIST, C_FUZZ, C_FOLD };   /* the curves */
static const uint8_t curve_of[WF_MODELS] = { C_TAPE, C_TUBE, C_AMP2, C_DIST, C_FUZZ, C_FOLD, C_DIST };
#define K(i) ((int32_t)wf_k8[i])                         /* one-pole coefficient at 10 Hz * 2^(i/8) */
#define SV(i) ((int32_t)wf_svf8[i])                      /* state-variable tuning at 10 Hz * 2^(i/8) */
static inline int32_t svq(int32_t iq) { const int32_t i = iq >> 8, f = iq & 255; return SV(i) + (((SV(i + 1) - SV(i)) * f) >> 8); }   /* iq: Q8 */
static const uint8_t lowcut_k[WF_LOWCUTS] = { 0, 8, 13, 16, 21, 24, 27, 31, 35, 39, 43, 47 };
static const uint8_t highcut_k[WF_HIGHCUTS] = { 53, 58, 61, 66, 69, 72, 74, 77, 80, 82, 85, 0 };   /* 1k .. 16k, OFF */

static inline int32_t clampi(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
/* a * b >> 15, a 32-bit, b Q15 (|b| <= 32768): two 16 x 16 products */
/* a x b / 2^15, floored, exactly as (a >> 15) * b + (((a & 0x7fff) * b) >> 15), for any a and a b of 16 bits (every
 * caller's: Q15 coefficients and gains). 0.12: in two 16 x 16 multiplies, one cycle each on the Blackfin, where the
 * two 32-bit ones took several (Tim at 0.11: BARK and WHINE on the master ran over its time and were muted); a >> 15
 * has 17 bits, so it goes in as its top 16 and its lowest bit is added back */
#if defined(WF_OLD_MQ15)
static inline int32_t mq15(int32_t a, int32_t b) { return (a >> 15) * b + (((a & 0x7fff) * b) >> 15); }
#else
#ifdef WF_CHECK_MQ
extern void wf_mq_bad(int32_t b);
#define MQ_CHECK(b) do { if ((b) < -32768 || (b) > 32767) wf_mq_bad(b); } while (0)
#else
#define MQ_CHECK(b) ((void)0)
#endif
/* (0.19) a x b of two 16-bit values in one 16 x 16 multiply: on the Blackfin written out, since GCC, seeing a >> 16 fit,
 * dropped the casts and made mq15's high half a 32-bit multiply (3 cycles, 49 of them in WHINE's loop; Chop And
 * Punch's mul16). The same product to the bit: (IS) is the signed integer 16 x 16 GCC itself uses for the low half */
static inline __attribute__((always_inline)) int32_t mul16(int32_t a, int32_t b)
{
#if defined(__bfin__) && !defined(OP1_HOST) && !defined(WF_MQ_C)
    int32_t r; __asm__("%0 = %1.L * %2.L (IS);" : "=d"(r) : "d"(a), "d"(b)); return r;
#else
    return (int32_t)(int16_t)a * (int16_t)b;
#endif
}
static inline int32_t mq15(int32_t a, int32_t b)
{
    MQ_CHECK(b);
    const int32_t hi = a >> 15;
    const int32_t h = mul16(hi >> 1, b), l = (int32_t)(int16_t)(a & 0x7fff) * (int16_t)b;
    return h * 2 + (-(hi & 1) & b) + (l >> 15);
}
#endif
static inline int32_t lp1(int32_t *s, int32_t x, int32_t k) { *s += mq15((x << 8) - *s, k); return *s >> 8; }
static inline int32_t lpv(int32_t *s, int32_t x, int32_t k) { *s += mq15(x - *s, k); return *s; }   /* Q12, no shift */
/* a Chamberlin state-variable filter's band-pass (peak gain 1 / q), states Q23 */
static inline int32_t svf(int32_t *lp, int32_t *bp, int32_t x, int32_t f, int32_t q)
{
    *lp += mq15(*bp, f);
    *bp += mq15((x << 8) - *lp - mq15(*bp, q), f);
    return *bp >> 8;
}

/* the curve's antiderivative at v (Q12): a straight line past +-WF_T, except FOLD, which repeats (every 4 knees) */
/* (0.24) the _t forms take the tables (f, F, the reciprocal) as pointers: WHINE's may be its copy in L1 (wf_tabs) */
static inline __attribute__((always_inline)) int32_t Fv_t(int c, int32_t v, const int16_t *f, const int32_t *F)
{
    if (c == C_FOLD) v = ((v + WF_T) & (2 * WF_T - 1)) - WF_T;
    /* past the table, a line: (v - T) * f, exactly (mq15 splits the product: FUZZ's +54 dB takes v to ~8M), x 16 for Q16 */
    else if (v >= WF_T) return F[WF_N] + (mq15(v - WF_T, f[WF_N]) << 4);
    else if (v <= -WF_T) return F[0] + (mq15(v + WF_T, f[0]) << 4);
    const int32_t u = v + WF_T, i = u >> WF_SHIFT, fr = u & ((1 << WF_SHIFT) - 1);
    return F[i] + (((F[i + 1] - F[i]) * fr) >> WF_SHIFT);
}
static inline __attribute__((always_inline)) int32_t Fv(int c, int32_t v) { return Fv_t(c, v, wf_f[c], wf_F[c]); }
static inline __attribute__((always_inline)) int32_t fv_t(int c, int32_t v, const int16_t *f)   /* the curve itself, Q15 */
{
    if (c == C_FOLD) v = ((v + WF_T) & (2 * WF_T - 1)) - WF_T;
    else if (v >= WF_T) return f[WF_N];
    else if (v <= -WF_T) return f[0];
    const int32_t u = v + WF_T, i = u >> WF_SHIFT, fr = u & ((1 << WF_SHIFT) - 1);
    return f[i] + (((f[i + 1] - f[i]) * fr) >> WF_SHIFT);
}
static inline __attribute__((always_inline, unused)) int32_t fv(int c, int32_t v) { return fv_t(c, v, wf_f[c]); }
/* leading zeros of a positive x (0 < x < 2^31): the Blackfin's SIGNBITS counts the redundant sign bits, one fewer */
static inline int clz32(int32_t x) { return __builtin_clrsb(x) + 1; }
/* first-order ADAA: the average of f between the last input and this one, (F(v) - F(v')) / (v - v'), as a product with
 * a reciprocal from a table (both normalised by the same shift so they fit 16 bits); f at the midpoint when they're
 * too close to divide. FOLD's F repeats, so the wrapped difference is exact however far v moved. */
static inline __attribute__((always_inline)) int32_t shape_t(int c, int32_t v, wf_adaa *s, const int16_t *tf, const int32_t *tF,
                                                               const int32_t *rc)
{
#ifdef WF_NO_ADAA                                        /* test/alias.c's comparison: the bare curve */
    s->vp = v; return fv_t(c, v, tf);
#endif
    const int32_t F = Fv_t(c, v, tf, tF);
    int32_t dv = v - s->vp, dF = F - s->Fp, y;
    if (dv > -32 && dv < 32) y = fv_t(c, (v + s->vp) >> 1, tf);
    else {
        const int neg = dv < 0; const uint32_t a = (uint32_t)(neg ? -dv : dv);
        const int sh = clz32((int32_t)a) - 17;                    /* a << sh in [2^14, 2^15) */
        int32_t an, fn;
        if (sh >= 0) { an = (int32_t)(a << sh); fn = dF << sh; } else { an = (int32_t)(a >> -sh); fn = dF >> -sh; }
        const int32_t j = an - 16384, i = j >> 6, fr = j & 63;
        const int32_t r = rc[i] - (((rc[i] - rc[i + 1]) * fr) >> 6);   /* 2^29 / an */
        fn = clampi(fn, -640000, 640000);               /* F is Q16 over v's Q12: fn ~ 16 x f x an */
        y = ((fn >> 2) * (r >> 4)) >> 12;                /* fn * 2^11 / an: the average of f, Q15 */
        if (neg) y = -y;
    }
    s->vp = v; s->Fp = F;
    return clampi(y, -40000, 40000);
}
static inline __attribute__((always_inline)) int32_t shape(int c, int32_t v, wf_adaa *s) { return shape_t(c, v, s, wf_f[c], wf_F[c], wf_recip); }

/* (0.24) WHINE's per-sample tables, copied into a track's L1 claim after the state (woof.c claim): reads there are one
 * cycle, never a cold SDRAM line. The same numbers, so the sound is the same to the bit */
_Static_assert(WF_N + 1 == WF_TAB_N, "wf_tab's size");
const wf_tab *wf_tabs;
uint32_t wf_tab_tag(void) { return (uint32_t)(uintptr_t)wf_recip ^ 0x57484E45u; }   /* "WHNE", this load's */
void wf_tab_fill(wf_tab *t)                              /* (through volatile: a plain copy loop becomes a memcpy call) */
{
    volatile int16_t *const d = t->fd, *const f = t->ff;
#ifdef WF_WHINE_ADAA_FOLD
    volatile int32_t *const F = t->Ff, *const r = t->rc;
    for (int i = 0; i < WF_TAB_N; i++) { d[i] = wf_f[C_DIODE][i]; f[i] = wf_f[C_FOLD][i]; F[i] = wf_F[C_FOLD][i]; }
    for (int i = 0; i < 257; i++) r[i] = wf_recip[i];
#else
    for (int i = 0; i < WF_TAB_N; i++) { d[i] = wf_f[C_DIODE][i]; f[i] = wf_f[C_FOLD][i]; }
#endif
    *(volatile uint32_t *)&t->tag = wf_tab_tag();
}

void wf_init(wf_state *s)
{
    uint8_t *b = (uint8_t *)s; for (unsigned i = 0; i < sizeof *s; i++) b[i] = 0;
    s->out_q12 = 4096; s->cgain_q12 = 4096; s->match_q13 = 8192; s->cenv_db = -96 * 256;
    s->rng = 1; s->bite_m = -1; s->bite_c = 1;
}

static inline int32_t interp65(const int32_t *t, int di, int df) { return t[di] + (di < 64 ? (((t[di + 1] - t[di]) * df) >> 9) : 0); }
static inline int32_t match_at(int row, int di, int df) { const int16_t *r = wf_match[row]; return r[di] + (di < 64 ? (((r[di + 1] - r[di]) * df) >> 9) : 0); }

/* the controls, once a block: targets, then a quarter of the way there (no zipper noise) */
static void wf_set(wf_state *s, const wf_params *p)
{
    const int m = clampi(p->model, 0, WF_MODELS - 1), d = clampi(p->drive, 0, 32767), di = d >> 9, df = d & 511;
    const int32_t g = interp65(wf_gain[m], di, df), g1 = interp65(wf_gain1, di, df);
    int32_t mt = match_at(m, di, df);
    if (m == WF_M_BITE) {                                /* BITE's level hangs on its operator too: bare, then toward it */
        const int32_t t3 = clampi(p->tone, 0, 32767) * 3, zone = t3 >> 15, bare = match_at(WF_MODELS, di, df);
        mt = bare + mq15(match_at(zone == 1 ? WF_M_BITE : WF_MODELS + 1 + (zone >> 1), di, df) - bare, t3 - (zone << 15));
    }
#ifdef WF_CALIB
    mt = 8192;
#endif
    if (!s->started) { s->gain_q8 = g; s->gain1_q8 = g1; s->match_q13 = mt; s->mix_q15 = p->mix; s->tone_q15 = p->tone; s->started = 1; }
    s->gain_q8 += (g - s->gain_q8) >> 2; s->gain1_q8 += (g1 - s->gain1_q8) >> 2; s->match_q13 += (mt - s->match_q13) >> 2;
    s->mix_q15 += (p->mix - s->mix_q15) >> 2; s->tone_q15 += (p->tone - s->tone_q15) >> 2;
    if (m != s->model) {                                 /* a new model: re-anchor ADAA on the new curves, clear the ring */
        s->model = m; s->a1.Fp = Fv(curve_of[m], s->a1.vp); s->a2.Fp = Fv(m == WF_M_AMP ? C_AMP1 : C_DIODE, s->a2.vp);
        for (int i = 0; i < 512; i++) s->ring[i] = 0;
    }
    s->fat = p->fat;
    s->k_lc = (int16_t)(lowcut_k[clampi(p->lowcut, 0, WF_LOWCUTS - 1)] ? K(lowcut_k[clampi(p->lowcut, 0, WF_LOWCUTS - 1)]) : 0);
    s->k_hc = (int16_t)(highcut_k[clampi(p->highcut, 0, WF_HIGHCUTS - 1)] ? K(highcut_k[clampi(p->highcut, 0, WF_HIGHCUTS - 1)]) : 0);
    const int t = s->tone_q15;
    if (m == WF_M_DIST) s->k_tone_lp = (int16_t)K(45 + ((t * 37) >> 15));            /* 500 Hz .. 12 kHz */
    s->k_roll = (int16_t)K(69 + ((t * 8) >> 15));                                    /* AMP's speaker: 4 .. 8 kHz */
    s->k_gbw = (int16_t)K(81 - ((d * 23) >> 15));                                    /* at 2x: 20 kHz .. 3 kHz */
    /* BITE, on a taper that starts already crunchy and speeds up (0.6 linear, 0.4 squared): 4.5 .. 13 bits dropped, the
     * last one faded in so every bit of the knob counts (4.5 at 0 %, 6 at 25 %, 8 at 50 %, 10 at 75 %, 12 at 90 %, 3-bit
     * at the top), grains of 2 .. 256 samples, the operator on the four bits over the dropped ones (at the top, the sign
     * bit too); the wrap is wf_gain's */
    const int32_t dt = mq15(d, 19661) + mq15((d * d) >> 15, 13107), nbq = 1152 + ((dt * 2176) >> 15), nb = nbq >> 8;
    s->bite_m = (int16_t)~((1 << nb) - 1); s->bite_m2 = (int16_t)~((1 << (nb + 1)) - 1); s->bite_f = (int16_t)(nbq & 255);
    s->bite_c = (int16_t)(1 << (1 + ((dt * 8) >> 15)));
    s->bite_o = (int16_t)(15 << nb);
    const int c = clampi(p->comp, 0, 100);                                           /* the comp's line, Q8 dB */
    s->comp_thr = -c * 77;                                                           /* 0 .. -30 dB */
    static int cs_c = -1; static int32_t cs_v;                                       /* (0.18) remembered: a division only when COMP moves */
    if (c != cs_c) { cs_c = c; cs_v = 256 - 256 * 526 / (526 + c * c); }             /* 1 - 1 / ratio: ratio 1, 2.2 at 25, 5.8 at 50, 20 at 100 */
    s->comp_slope = cs_v;
    s->comp_make = (-s->comp_thr * s->comp_slope * 3) >> 10;                         /* three quarters of the reduction back */
    s->out_q12 = wf_db[clampi(p->out, 0, WF_OUT_STEPS - 1)];
}

static int32_t db_to_q12(int32_t db_q8)                  /* 2^(dB / 6.02), Q12 (up to +48 dB) */
{
    const int32_t l = (db_q8 * 170) >> 10;               /* log2, Q8 */
    const int32_t ip = l >> 8, fr = l & 255, v = wf_exp2[(256 - fr) >> 2];   /* 2^(ip + 1) * 2^(-(256 - fr) / 256), Q14 */
    const int sh = ip - 1;
    return sh >= 0 ? (sh > 6 ? v << 6 : v << sh) : (-sh > 14 ? 0 : v >> -sh);
}
static int32_t level_db(int32_t peak)                    /* 20 log10(peak / 32768), Q8 dB */
{
    if (peak < 1) peak = 1;
    const int msb = 31 - clz32(peak);
    const int idx = ((uint32_t)peak << (31 - msb) >> 25) & 63;
    return (((msb - 15) << 8) + wf_log2[idx]) * 1541 >> 8;
}

/* WHINE at 2x: the loop (the input, plus its own output a moment ago through three resonant modes, into a soft stage, so
 * a whine builds at the modes until that stage saturates: like a speaker's breakup modes, fixed, and the one the playing
 * feeds most wins), then the wavefolder on the result (a folder in the loop would scatter the feedback rather than
 * build it: its slope flips sign at every fold) */
#ifdef WF_WHINE_2X                                    /* 0.1 .. 0.13: the loop at 2x */
#define WHINE_DELAY 8                                     /* 2x samples: 0.09 ms, so the modes alone set the pitches */
#else
#define WHINE_DELAY 4                                     /* 0.09 ms at 1x */
#endif
static const int16_t whine_g[3] = { 32767, 22938, 16384 };   /* the modes' levels: 1, 0.7, 0.5 */
/* pv: the probe build's variant (WF_PROBE, woofprobe/: COMP picks it, for timing on the OP-1), 0 everywhere else: a
 * constant, so the normal build's code is as before. 2 the fold without ADAA, 3 the diode stage without, 4 the loop with
 * 2 modes, 5 TONE's resonance with 1 filter, 6 all four ("WHINE lite"); none of them is in a release */
#ifdef WF_WHINE_ADAA_FOLD                               /* up to 0.24: the fold with ADAA */
#define PV_BARE_FOLD(pv) ((pv) == 2 || (pv) == 6 || (pv) == 8)   /* (0.24) 8: the fold bare and 2 modes, 1res not */
#else                                                   /* (0.25; Tim on the 0.24 probe's combo: "I'm cool with the sound")
                                                         * the bare fold, ~6-8k a block less */
#define PV_BARE_FOLD(pv) ((void)(pv), 1)
#endif
#ifdef WF_WHINE_ADAA_DIODE                              /* up to 0.23: the loop's diode stage with ADAA */
#define PV_BARE_DIODE(pv) ((pv) == 3 || (pv) == 6)
#else                                                   /* (0.24; Tim on the probe's variant: "diode sounds good") the bare
                                                         * curve: ~6k a block less on the OP-1, a little more aliasing */
#define PV_BARE_DIODE(pv) ((void)(pv), 1)
#endif
#ifdef WF_WHINE_3MODES                                  /* up to 0.24: the loop's three modes */
#define PV_MODES(pv) ((pv) == 4 || (pv) == 6 || (pv) == 8 ? 2 : 3)
#else                                                   /* (0.25, the combo with the fold) the 2 lowest, TONE's and ~2.4x */
#define PV_MODES(pv) ((void)(pv), 2)
#endif
#define PV_ONE_RES(pv) ((pv) == 5 || (pv) == 6)
/* (0.19) always inlined: GCC had kept it a function, called once a sample, so WHINE's was the one sample loop
 * without a hardware loop (LSETUP), and paid a call, its saves and spills every sample */
static inline __attribute__((always_inline)) int32_t whine(wf_state *s, int32_t v, const int32_t *f, int32_t fbc, int32_t fg, int32_t q, const int32_t *qg, const int pv,
                                                             const int16_t *td, const int16_t *tf, const int32_t *tF, const int32_t *tr)
{
    const int32_t tap = s->ring[(s->ri - WHINE_DELAY) & 511];
    int32_t bp = 0;
    /* Q 5 .. 10 with DRIVE (7.2 at 75 %), unity peaks: each mode times q and its level, as one factor per block (qg,
     * 0.12: one multiply a mode, where two in a row took a step more; the same to its last bit or so) */
    for (int k = 0; k < PV_MODES(pv); k++) bp += mq15(svf(&s->fbl[k], &s->fbb[k], tap, f[k], q), qg[k]);
    { const int32_t a = bp < 0 ? -bp : bp; if (a > s->fb_peak) s->fb_peak = a; }
    const int32_t y = PV_BARE_DIODE(pv) ? fv_t(C_DIODE, v + mq15(clampi(bp, -32767, 32767), fbc), td)
                                        : shape(C_DIODE, v + mq15(clampi(bp, -32767, 32767), fbc), &s->a2);
    s->ring[s->ri] = (int16_t)clampi(y, -32767, 32767); s->ri = (s->ri + 1) & 511;
    return PV_BARE_FOLD(pv) ? fv_t(C_FOLD, mq15(y, fg), tf) : shape_t(C_FOLD, mq15(y, fg), &s->a1, tf, tF, tr);
}

/* the per-sample loop, a copy for each model (0.12: m a constant, so every "which model" test folds away and each
 * model's loop keeps only its own work; Tim: squeeze every OP-1 plugin for efficiency) */
typedef struct { int32_t t, gq, g1q, c_old, c_new, ge_old, ge_new, fb_old, fb_new, f_fb[3], f_res[2], qg[3]; const int16_t *wr; int32_t byp_to;
                 const int16_t *td, *tf; const int32_t *tF, *tr; } wf_blk;   /* (0.24) WHINE's tables: wf_tabs or the code's */
static inline __attribute__((always_inline)) int32_t wf_loop(wf_state *s, const wf_blk *bk, const int m, int16_t *buf,
                                                              const int16_t *model_in, int32_t *wet_out, const int32_t *wet_in, const int pv)
{
    const int c = curve_of[m];
    const int32_t t = bk->t, gq = bk->gq, g1q = bk->g1q, c_old = bk->c_old, c_new = bk->c_new, ge_old = bk->ge_old, ge_new = bk->ge_new,
                  fb_old = bk->fb_old, fb_new = bk->fb_new, byp_to = bk->byp_to;
    const int32_t *f_fb = bk->f_fb, *f_res = bk->f_res;
    const int16_t *wr = bk->wr;
    const int16_t *const td = bk->td, *const tf = bk->tf; const int32_t *const tF = bk->tF, *const tr = bk->tr;
    int32_t peak = 0;
    for (int n = 0; n < WF_BLOCK; n++) {
        const int32_t x = buf[n];
        /* (0.1 .. 0.4 had LOW CUT here, one pole into the drive: the drive grew the lows back, under 1 dB off at 40 Hz;
         * Tim at 0.4: it does nothing. It's after the mix now, with HIGH CUT) */
        /* the dry signal, delayed to the oversampler's 15 samples */
        s->dry[s->dri] = s->dry[s->dri + 16] = (int16_t)clampi(x, -32767, 32767);
        const int32_t dry = s->dry[s->dri + 1];      /* 15 back: the ring is 16 long */
        s->dri = (s->dri + 1) & 15;
        int32_t y;
        if (wet_in) y = wet_in[n];                       /* the other side ran the drive */
        else {
        const int32_t xm = model_in ? model_in[n] : x;  /* what goes into the drive */
        /* FAT and the model's pre-EQ */
        int32_t w = xm;
        if (s->fat) w += lp1(&s->fat_lp, xm, K(31));    /* + 6 dB under ~150 Hz */
        switch (m) {
        case WF_M_TAPE: {   /* pre-emphasis (+6 dB over 3.3 kHz: the highs hit the tape harder), the head bump at 100 Hz */
            const int32_t hi = w - lp1(&s->pre_a, w, K(67));
            w = w + hi + mq15(lp1(&s->pre_b, w, K(27)), 9830); break; }
        case WF_M_TUBE: w = w - lp1(&s->pre_a, w, K(16)); break;                                       /* 40 Hz */
        case WF_M_AMP: w = w - lp1(&s->pre_a, w, K(24));                                               /* 80 Hz, and the */
            w += mq15(w - lp1(&s->pre_b, w, K(57)), 13107); break;                                     /* bright cap, +3 dB */
        case WF_M_DIST: w = w - lp1(&s->pre_a, w, K(21)); break;                                       /* 60 Hz */
        case WF_M_FUZZ: { const int32_t h = w - lp1(&s->pre_a, w, K(11)); w = h + mq15(lp1(&s->pre_b, h, K(31)), 26214); break; }   /* 25 Hz, +bass */
        case WF_M_WHINE: w = w - lp1(&s->pre_a, w, K(29));                                              /* 120 Hz, and */
            w += mq15(w - lp1(&s->pre_b, w, K(60)), 19661); break;                                     /* presence, +4 dB */
        default: w = w - lp1(&s->pre_a, w, K(16));
        }
        /* the envelope (2 ms up, 150 ms down) for sag, bias and WHINE's gains */
        {   const int32_t a = xm < 0 ? -xm : xm, e = s->env >> 8;
            s->env += mq15((a << 8) - s->env, a > e ? K(24) : 5); }
        const int32_t env = clampi(s->env >> 8, 0, 32767);
        int32_t ge = gq, bias = 0;                       /* bias in the signal's own scale (x/4): it shifts the wave by a share of its level */
        if (m == WF_M_TUBE) { ge = gq - mq15(gq, env >> 2); bias = (env * 3932) >> 17; }   /* sag; the operating point rides the level (+12 %) */
        else if (m == WF_M_TAPE) ge = gq - mq15(gq, (env * 5) >> 5);
        else if (m == WF_M_AMP) ge = gq - mq15(gq, env >> 2);                           /* the power stage sags */
        else if (m == WF_M_FUZZ) bias = -((env * 9830) >> 17);                         /* starved (-30 %): it sputters as it fades */
        else if (m == WF_M_WHINE) ge = ge_old + (((ge_new - ge_old) * n) >> 6);
        else if (m == WF_M_BITE) {
            /* BITE, at 1x: the gain into a 16-bit word (past 80 % DRIVE it wraps around), the dropped bits, then TONE's
             * operator, on the four bits over the dropped ones (so DRIVE takes it from fizz to wreckage), between it and
             * a grain of itself one grain back: AND (the grain's first sample: held, gated), XOR (the grain backwards:
             * buzzing), OR (its last sample: bits forced on) */
            int16_t a = (int16_t)((w * s->gain_q8) >> 8);
            { const int32_t lo = a & s->bite_m, hi = a & s->bite_m2; a = (int16_t)(lo + (((hi - lo) * s->bite_f) >> 8)); }
            s->ring[s->ri] = a;
            const int cs = s->bite_c, back = s->ri - cs, zone = (t * 3) >> 15;
            const int r = zone == 0 ? back & ~(cs - 1) : zone == 1 ? back ^ (cs - 1) : back | (cs - 1);
            const int16_t b = s->ring[r & 511];
            const int16_t om = s->bite_o, om2 = (int16_t)(om << 1);   /* the operator's bits, and one higher: faded too */
            const int16_t o1 = zone == 0 ? (int16_t)(a & (b | ~om)) : zone == 1 ? (int16_t)(a ^ (b & om)) : (int16_t)(a | (b & om));
            const int16_t o2 = zone == 0 ? (int16_t)(a & (b | ~om2)) : zone == 1 ? (int16_t)(a ^ (b & om2)) : (int16_t)(a | (b & om2));
            const int32_t o = o1 + (((o2 - o1) * s->bite_f) >> 8);
            w = a + mq15(o - a, t * 3 - (zone << 15));   /* how far into its zone TONE is: how much of the operator */
            s->ri = (s->ri + 1) & 511;
        }
#ifndef WF_WHINE_2X
        if (m == WF_M_WHINE) {   /* WHINE at 1x (0.14; Tim: it was too slow on a busy drum track): its loop once a
                                  * sample, the modes tuned an octave up to match, its input 15 samples late so the
                                  * drive stays with the dry sound as the oversampler's delay kept it */
            s->wd[s->wdi] = s->wd[s->wdi + 16] = (int16_t)clampi(w >> 2, -32767, 32767);
            const int32_t xd = s->wd[s->wdi + 1];
            s->wdi = (s->wdi + 1) & 15;
            const int32_t fbc = fb_old + (((fb_new - fb_old) * n) >> 6), fg = s->gain_q8 << 4;
            y = whine(s, (xd * ge) >> 7, f_fb, fbc, fg, wr[0], bk->qg, pv, td, tf, tF, tr);
        } else {
#endif
        /* up to 2x */
        const int16_t xin = (int16_t)clampi(w >> 2, -32767, 32767);
        s->up[s->ui] = s->up[s->ui + 16] = xin;
        int32_t acc = 0;
        for (int k = 0; k < 16; k++) acc += wf_hb[k] * s->up[s->ui + 16 - k];
        const int32_t ua = clampi(acc >> 15, -32767, 32767), ub = s->up[s->ui + 16 - WF_HB_DELAY];
        s->ui = (s->ui + 1) & 15;
        /* the gain and the curve, twice */
        int32_t ya, yb;
        if (m == WF_M_BITE) { ya = ua << 2; yb = ub << 2; }                          /* already mangled */
        else if (m == WF_M_WHINE) {
            const int32_t fbc = fb_old + (((fb_new - fb_old) * n) >> 6);
            const int32_t fg = s->gain_q8 << 4;          /* DRIVE: how far past the first fold, 1.2 .. 6 knees */
            ya = whine(s, (ua * ge) >> 7, f_fb, fbc, fg, wr[0], bk->qg, pv, td, tf, tF, tr); yb = whine(s, (ub * ge) >> 7, f_fb, fbc, fg, wr[0], bk->qg, pv, td, tf, tF, tr);
        } else {
            int32_t va, vb;
            if (m == WF_M_AMP) {                         /* stage 1, the coupling (160 Hz high-pass), stage 2 */
                int32_t pa = shape(C_AMP1, (ua * g1q) >> 7, &s->a2); pa -= lp1(&s->is_lp, pa, K(40));
                int32_t pb = shape(C_AMP1, (ub * g1q) >> 7, &s->a2); pb -= lp1(&s->is_lp, pb, K(40));
                va = ((pa >> 2) * ge) >> 7; vb = ((pb >> 2) * ge) >> 7;
            } else {
                va = (clampi(ua + bias, -32767, 32767) * ge) >> 7; vb = (clampi(ub + bias, -32767, 32767) * ge) >> 7;
                if (m == WF_M_DIST) { va = lpv(&s->gbw, va, s->k_gbw); vb = lpv(&s->gbw, vb, s->k_gbw); }   /* the op-amp runs out of bandwidth */
            }
            ya = shape(c, va, &s->a1); yb = shape(c, vb, &s->a1);
        }
        /* down to 1x: the odd phase through the 16 taps, the even one through the centre */
        s->dn[s->di] = s->dn[s->di + 16] = (int16_t)clampi(yb, -32767, 32767);
        acc = 0;
        for (int k = 0; k < 16; k++) acc += wf_hb[k] * s->dn[s->di + 16 - k];
        s->dn[48 + (s->di & 7)] = (int16_t)clampi(ya, -32767, 32767);
        const int32_t centre = s->dn[48 + ((s->di + 1) & 7)];   /* the even output 7 pairs back */
        s->di = (s->di + 1) & 15;
        y = (acc >> 16) + (centre >> 1);
#ifndef WF_WHINE_2X
        }
#endif
        /* DC, the model's post-EQ and TONE */
        y -= lp1(&s->dc_lp, y, K(2));
        switch (m) {
        case WF_M_TAPE: case WF_M_TUBE: {
            if (m == WF_M_TAPE) y -= mq15(y - lp1(&s->post_a, y, K(67)), 9830);   /* de-emphasis, part way: +3 dB over 3.3 kHz is left */
            else y = lp1(&s->post_a, y, K(73));                                     /* 5.5 kHz */
            const int32_t lo = lp1(&s->tone_lp, y, K(53)), hi = y - lo;             /* tilt about 1 kHz */
            y += mq15(hi - lo, t - 16384); break; }
        case WF_M_AMP:      /* the speaker: a thump at 110 Hz (+4 dB), presence at 2.4 kHz (TONE: 0 .. +7 dB), two poles at 4 .. 8 kHz */
            y += mq15(svf(&s->sv1_lp, &s->sv1_bp, y, SV(28), 16384), 9830);
            y += mq15(svf(&s->sv2_lp, &s->sv2_bp, y, SV(63), 21845), (t * 26214) >> 15);
            y = lp1(&s->post_a, y, s->k_roll); y = lp1(&s->post_b, y, s->k_roll); break;
        case WF_M_DIST: y = lp1(&s->tone_lp, y, s->k_tone_lp); break;
        case WF_M_FUZZ: {
            const int32_t lo = lp1(&s->tone_lp, y, K(44)), hi = y - lp1(&s->tone_hp, y, K(54));   /* 450 Hz / 1.1 kHz */
            y = lo + mq15(hi - lo, t); break; }
        case WF_M_WHINE: {   /* the torn cone: past a sixth of its travel it rattles (noise riding the excursion, above 1 kHz)
                             * and it won't push back as far; then TONE's resonance (peaks on the first two modes, rising
                             * with DRIVE: it sweeps like a resonant filter, and where it peaks is where the loop whines);
                             * then sizzle (+3.5 .. +6 dB over 2.5 kHz, with TONE) */
            const int32_t ex = lp1(&s->post_a, y, K(29)), over = (ex < 0 ? -ex : ex) - 5000;
            int32_t bz = 0;
            if (over > 0) { s->rng = s->rng * 1664525u + 1013904223u; bz = (((int32_t)(s->rng >> 16) - 32768) * over) >> 16; }
            y += bz - lp1(&s->post_b, bz, K(53));
            if (y < -24000) y = -24000 + ((y + 24000) >> 3);
            y -= lp1(&s->post_c, y, K(2));                                   /* the lopsided cone's DC */
            y += mq15(svf(&s->sv1_lp, &s->sv1_bp, y, f_res[0], wr[1]), wr[2]);   /* Q 2.5 .. 5.5, +2 .. +13 dB with DRIVE (Q 3.8, +8.5 at 75 %) */
            if (!PV_ONE_RES(pv)) y += mq15(svf(&s->sv2_lp, &s->sv2_bp, y, f_res[1], wr[1]), wr[3]);   /* 0.65 of that in dB */
            y += mq15(y - lp1(&s->tone_lp, y, K(64)), 16384 + (t >> 1)); break; }
        default: break;
        }
        y = mq15(clampi(y, -1048576, 1048575), s->match_q13) << 2;   /* the level match, Q13 */
        if (wet_out) wet_out[n] = y;
        }
        if (m == WF_M_WHINE) {   /* the input's own lows (under ~110 Hz, two poles), clean, back under it: its 120 Hz
                                  * high-pass and the folder took them (after the match: the subs stay as they came in) */
            const int32_t sub = lp1(&s->sub2, lp1(&s->sub1, dry, K(33)), K(33));
#ifdef WF_CALIB
            if (wf_calib_part == 2) y = 0;
            if (wf_calib_part != 1)
#endif
            y += sub;
        }
        /* MIX, then (all after the drive, on dry and wet together) LOW CUT, HIGH CUT (two poles each, 12 dB/oct), COMP, OUTPUT */
        int32_t o = dry + mq15(y - dry, s->mix_q15);
        if (s->k_lc) { o -= lp1(&s->lc1, o, s->k_lc); o -= lp1(&s->lc2, o, s->k_lc); }
        if (s->k_hc) { o = lp1(&s->hc1, o, s->k_hc); o = lp1(&s->hc2, o, s->k_hc); }
        { const int32_t a = o < 0 ? -o : o; if (a > peak) peak = a; }
        o = (o * (c_old + (((c_new - c_old) * n) >> 6))) >> 12;
        o = (o * s->out_q12) >> 12;
        /* bypass: 12 ms to the untouched input */
        s->byp += s->byp < byp_to ? 8 : s->byp > byp_to ? -8 : 0;
        if (s->byp) o += ((x - o) * s->byp) >> 12;
        buf[n] = (int16_t)clampi(o, -32767, 32767);
    }
    return peak;
}

/* model_in: the drive's input, if not buf's own (the master's one drive for both sides, 0.12); wet_out: the drive's
 * output, level matched, for the other side; wet_in: that, instead of running the drive here. The dry sound, the
 * WHINE's subs, MIX, the cuts, COMP, LEVEL and BYPASS are always this side's own. */
#ifndef WF_NO_WGATE
/* (0.22) WHINE's gate shut by this state's slow envelope and by the input's envelope it moves toward: then the slow
 * envelope changes nothing a block does but itself (the loop's gain is 0 whatever it is), so woof.c's rest may leave it
 * out, as for the other models (exact) */
int wf_whine_shut(const wf_state *s)
{
    const int32_t a = level_db(clampi(s->env2 >> 8, 1, 32767)), b = level_db(clampi(s->env >> 8, 1, 32767));
    return clampi(((a + (42 << 8)) * 10923) >> 10, 0, 32767) == 0 && clampi(((b + (42 << 8)) * 10923) >> 10, 0, 32767) == 0;
}
#endif
void wf_render(wf_state *s, const wf_params *p, int16_t *buf) { wf_render_x(s, p, buf, 0, 0, 0); }
void wf_render_x(wf_state *s, const wf_params *p, int16_t *buf, const int16_t *model_in, int32_t *wet_out, const int32_t *wet_in)
{
    wf_set(s, p);
    const int m = s->model;
    const int32_t t = s->tone_q15;
    const int32_t gq = s->gain_q8 >> 2, g1q = s->gain1_q8 >> 2;   /* v = x/4 * g / 128 (Q12 knee) with the /4 headroom below */
    const int32_t c_old = s->cgain_q12;
    int32_t c_new = 4096, peak = 0;
    if (s->comp_slope) {                                 /* the comp's gain for this block, from the last block's peaks */
        const int32_t over = s->cenv_db - s->comp_thr;
        c_new = db_to_q12((over > 0 ? -((over * s->comp_slope) >> 8) : 0) + s->comp_make);
    }
    const int32_t fdb = level_db(clampi(s->env >> 8, 1, 32767));   /* the input's level, as the block starts */
    /* WHINE: an auto-gain (crushing the dynamics: the loop sees the same level whatever comes in), and the feedback's gain:
     * pulled back on a hit and up again as it fades, gone ~a second into silence, and choked by its own whine (when the
     * loop runs away, past -9 dB, it turns itself down at once and lets go over ~190 ms: it swells, chokes, swells) */
    const int32_t ge_old = s->whine_ge, fb_old = s->fb_c;
    int32_t ge_new = ge_old, fb_new = fb_old, f_fb[3] = { 0, 0, 0 }, f_res[2] = { 0, 0 };
    const int16_t *wr = wf_whine[clampi(p->drive, 0, 32767) >> 9];   /* WHINE's resonance at this DRIVE (wf_tables.h) */
    if (m == WF_M_WHINE) {
        ge_new = (64 * db_to_q12(clampi(-fdb, 0, 36 << 8))) >> 12;                          /* the loop's stage at its knee */
        const int32_t sdb = level_db(clampi(s->env2 >> 8, 1, 32767));
        const int32_t duck = 19661 + ((clampi(sdb - fdb, 0, 12 << 8) * 4369) >> 10);       /* 60 % on a hit .. all 12 dB on */
        const int32_t gate = clampi(((sdb + (42 << 8)) * 10923) >> 10, 0, 32767);           /* -30 dB .. gone at -42 */
        if (!gate) {                                     /* gone quiet: let the filters die away (fixed point's truncation
                                                          * would keep a high-Q one ringing a few LSBs, ~ -80 dBFS) */
            int32_t *const st[10] = { &s->fbl[0], &s->fbb[0], &s->fbl[1], &s->fbb[1], &s->fbl[2], &s->fbb[2],
                                      &s->sv1_lp, &s->sv1_bp, &s->sv2_lp, &s->sv2_bp };
            for (int k = 0; k < 10; k++) *st[k] -= (*st[k] >> 3) + (*st[k] > 0) - (*st[k] < 0);
            s->sub1 -= (s->sub1 >> 3) + (s->sub1 > 0) - (s->sub1 < 0); s->sub2 -= (s->sub2 >> 3) + (s->sub2 > 0) - (s->sub2 < 0);
#ifndef WF_NO_WGATE
            /* (0.22) the soft gate's floor (Tim: "whine should maybe have a soft gate"): the gate above is the soft part
             * (the loop's gain follows the slow envelope down from -30 dB to nothing at -42, ~0.4 s, and comes back at
             * once with the sound); shut, its fade takes the loop's three modes and TONE's two resonances down 1/8 a
             * block, but fixed point leaves them in a limit cycle of a few LSBs (~ -78 dBFS) for ever, so WHINE never
             * came to rest. Once all ten are under 4 LSB they go to 0: the last of the tail, the sound above it as it was.
             * The subs (the dry lows) aren't touched */
            {   int32_t mx = 0;
                for (int k = 0; k < 10; k++) { const int32_t v = *st[k] < 0 ? -*st[k] : *st[k]; if (v > mx) mx = v; }
                if (mx < (4 << 8)) for (int k = 0; k < 10; k++) *st[k] = 0;
            }
#endif
        }
        const int32_t over = level_db(s->fb_peak) + (9 << 8), want = over > 0 ? -over * 3 : 0;   /* the music alone rarely gets there */
        s->pump_db += want < s->pump_db ? want - s->pump_db : (want - s->pump_db) >> 7;
        s->fb_peak = 0;
        const int32_t pump = clampi(db_to_q12(s->pump_db) << 3, 0, 32767);
        const int32_t base = 2458 + ((clampi(p->drive, 0, 32767) * 7782) >> 15);           /* loop gain 0.6 .. 2.5 */
        fb_new = mq15(mq15(mq15(base, duck), gate), pump);
        /* the modes: the others at 2.4 and 4.4 times the lowest */
        /* TONE puts the lowest mode at 104 .. 860 Hz (1x index 27 .. 51.4; Tim on 0.2's OP-1: 860 Hz is the highest that's
         * usable, the low end good; 0.1 had 270 .. 2.2k, 0.2 104 .. 1600), in 1/2048 octaves (interpolated: it glides);
         * at 2x: index - 8 */
        const int32_t iq = (19 << 8) + ((t * 6249) >> 15);
#ifdef WF_WHINE_2X
        f_fb[0] = svq(iq); f_fb[1] = svq(iq + (10 << 8)); f_fb[2] = svq(iq + (17 << 8));
#else
        f_fb[0] = svq(iq + (8 << 8)); f_fb[1] = svq(iq + (18 << 8)); f_fb[2] = svq(iq + (25 << 8));   /* at 1x (0.14) */
#endif
        f_res[0] = svq(iq + (8 << 8)); f_res[1] = svq(iq + (18 << 8));   /* the same first two, at 1x, for TONE's resonance */
    }
    wf_blk bk = { t, gq, g1q, c_old, c_new, ge_old, ge_new, fb_old, fb_new, { f_fb[0], f_fb[1], f_fb[2] }, { f_res[0], f_res[1] },
                  { mq15(wr[0], whine_g[0]), mq15(wr[0], whine_g[1]), mq15(wr[0], whine_g[2]) }, wr, p->bypass ? 4096 : 0,
                  wf_tabs ? wf_tabs->fd : wf_f[C_DIODE], wf_tabs ? wf_tabs->ff : wf_f[C_FOLD],
#ifdef WF_WHINE_ADAA_FOLD
                  wf_tabs ? wf_tabs->Ff : wf_F[C_FOLD], wf_tabs ? wf_tabs->rc : wf_recip };
#else
                  wf_F[C_FOLD], wf_recip };                 /* (0.25) not read: the fold is bare */
#endif
    switch (m) {
    case 0: peak = wf_loop(s, &bk, 0, buf, model_in, wet_out, wet_in, 0); break;
    case 1: peak = wf_loop(s, &bk, 1, buf, model_in, wet_out, wet_in, 0); break;
    case 2: peak = wf_loop(s, &bk, 2, buf, model_in, wet_out, wet_in, 0); break;
    case 3: peak = wf_loop(s, &bk, 3, buf, model_in, wet_out, wet_in, 0); break;
    case 4: peak = wf_loop(s, &bk, 4, buf, model_in, wet_out, wet_in, 0); break;
#ifdef WF_PROBE
    case 5: switch (p->probe) {
        case 2: peak = wf_loop(s, &bk, 5, buf, model_in, wet_out, wet_in, 2); break;
        case 3: peak = wf_loop(s, &bk, 5, buf, model_in, wet_out, wet_in, 3); break;
        case 4: peak = wf_loop(s, &bk, 5, buf, model_in, wet_out, wet_in, 4); break;
        case 5: peak = wf_loop(s, &bk, 5, buf, model_in, wet_out, wet_in, 5); break;
        case 6: peak = wf_loop(s, &bk, 5, buf, model_in, wet_out, wet_in, 6); break;
        case 8: peak = wf_loop(s, &bk, 5, buf, model_in, wet_out, wet_in, 8); break;   /* (0.24) "combo": fold + 2mode */
        default: peak = wf_loop(s, &bk, 5, buf, model_in, wet_out, wet_in, 0); break;
        } break;
#else
    case 5: peak = wf_loop(s, &bk, 5, buf, model_in, wet_out, wet_in, 0); break;
#endif
    default: peak = wf_loop(s, &bk, 6, buf, model_in, wet_out, wet_in, 0); break;
    }
    s->cgain_q12 = c_new; s->whine_ge = ge_new; s->fb_c = fb_new;
    {   const int32_t l = level_db(peak);                /* attack in a couple of blocks, release ~90 ms */
        s->cenv_db += l > s->cenv_db ? (l - s->cenv_db) >> 1 : (l - s->cenv_db) >> 6; }
    wf_env2_step(s);                                     /* the slow envelope: ~0.4 s down */
}
