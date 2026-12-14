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
#ifdef OP1_HOST
uint32_t host_cycles_two, host_cycles_one, host_cycles_mono;   /* the tests' stand-in for the cost (no CYCLES on the host) */
static uint32_t wf_cycles(void) { return 0; }
#define HOST_COST(c, k) ((c) = (k) == 1 ? host_cycles_two : (k) == 0 ? host_cycles_one : host_cycles_mono)
#else
static inline uint32_t wf_cycles(void) { uint32_t c; __asm__ volatile ("%0 = CYCLES;" : "=d"(c)); return c; }
#define HOST_COST(c, k) ((void)0)
#endif
static void near_limit(int pos, uint32_t c, volatile uint8_t *flag)   /* WF_NEAR_N blocks in a row near kennel's limit */
{
    if (c > WF_NEAR) { if (++wf_st.near[pos] >= WF_NEAR_N) { *flag = 1; wf_st.near[pos] = 0; } }
    else wf_st.near[pos] = 0;
}
#ifdef WF_CPU
/* the timing build (woofcpu, Chop And Punch's barcpu): the whole call's cycles a block, as kennel counts it (193,000 an
 * FX), for the shown position: the peak of the last 256 blocks (~0.4 s) and the peak since a word, BYPASS or the position
 * changed (that one alone restarts on a change, 0.19). Every block counts, the change's own too. The screen shows them in
 * thousands */
volatile uint32_t wf_cpu_now, wf_cpu_max;
static uint32_t cpu_win, cpu_who = 0xFFFFFFFFu; static uint16_t cpu_n;
#ifdef WF_PROBE
/* (0.23) the probe's readout: the window's average and peak; "twice" adds its warm pass alone, averaged, and leaves it
 * out of the block's own count (probe_extra) */
volatile uint32_t wf_cpu_avg, wf_cpu_warm;
static uint32_t cpu_sum, warm_sum, warm_n, probe_extra;
#endif
static void cpu_note(uint32_t who, uint32_t c)
{
    if (who != cpu_who) { cpu_who = who; wf_cpu_max = 0; }   /* (0.19) only the since-change peak restarts: under a
                                                      * modulated word (Heaven's Gates) the 0.4 s window kept restarting, "0k" */
    if (c > cpu_win) cpu_win = c;
    if (c > wf_cpu_max) wf_cpu_max = c;
#ifdef WF_PROBE
    cpu_sum += c;
    if (cpu_n + 1 >= 256) {                             /* the window's average, and the warm passes' (0.23) */
        wf_cpu_avg = cpu_sum >> 8; cpu_sum = 0;
        wf_cpu_warm = warm_n ? warm_sum / warm_n : 0; warm_sum = 0; warm_n = 0;
    }
#endif
    if (++cpu_n >= 256) { wf_cpu_now = cpu_win; cpu_win = 0; cpu_n = 0; }
}
#endif
static wf_state chain[4];                /* 0 synth, 1 drum, 2 the master's left, 3 its right (2 and 3 one block) */

/* the L1 pool (0.21, OP1_L1_API 2): a position's chains live in kennel's on-chip SRAM while Woof renders there (one cycle
 * a load or store, no cache, no SDRAM; ~185 loads and stores a sample a chain). chain[] is their home: the core copies
 * it in when Woof takes the partition and back once when Woof loses it, so the sound is the same either way. A track's
 * one state takes 1,600 of the FX partition's 8,320 B, the master's two (chain[2..3]) 3,200 of its 4,160. Claimed every
 * call (init and render), the pointer kept for that call only; 0 (no pool, an older core, another FX still in its
 * tail): chain[] itself. The host's stub always gives 0; -DWF_L1_EMU (test/l1_emu.c) stands in a core that copies in
 * and out, takes the partition away and gives it back, and poisons the home while it's away */
#ifdef WF_L1_EMU
void *wf_l1_emu(int part, void *home, uint32_t state_bytes, uint32_t bytes, int *fresh);   /* test/l1_emu.c */
#define WF_CLAIM wf_l1_emu
#elif defined(OP1_HOST)                                 /* the host: no pool (op1_l1.h's stub is FX_HOST_TEST's) */
static void *host_claim(int part, void *home, uint32_t sb, uint32_t b, int *fresh)
{ (void)part; (void)home; (void)sb; (void)b; *fresh = 0; return 0; }
#define WF_CLAIM host_claim
#else
#define WF_CLAIM op1_l1_claim_state
#endif
static wf_state *claim(int pos)                          /* the position's first chain (the master's right one after it) */
{
    const uint32_t n = (pos == OP1_FX_MASTER ? 2u : 1u) * (uint32_t)sizeof(wf_state);
#if !defined(WF_NO_L1TAB)                             /* (0.24) and WHINE's tables after the state (1,600 + 5,136 of the
                                                         * FX partition's 8,320; the master's 4,160 has no room for them) */
    const uint32_t nb = pos == OP1_FX_MASTER ? n : n + (uint32_t)sizeof(wf_tab);
#else
    const uint32_t nb = n;
#endif
    int fresh;
    wf_state *const s = (wf_state *)WF_CLAIM(op1_l1_fx_part(pos), &chain[pos], n, nb, &fresh);
#if !defined(WF_NO_L1TAB)
    if (s && pos != OP1_FX_MASTER) {                    /* new to us, or not this load's tables (the core only copies the state) */
        wf_tab *const t = (wf_tab *)(void *)(s + 1);
        if (fresh || t->tag != wf_tab_tag()) wf_tab_fill(t);
    }
#endif
    return s ? s : &chain[pos];
}

#ifdef OP1_HOST
uint32_t host_rest_skips;                               /* the tests' count of skipped blocks (rest, below) */
#endif
#ifndef WF_NO_REST
/* rest (0.20, Tim: Woof on the master cost 18 % of the block with nothing playing): once a position's chains reach an
 * exact resting state under a constant input (every sample the same, both sides: silence, or a DC offset), the blocks
 * after it are skipped, so long as the input, the words and the path stay the same. Exact: a block is taken as the
 * rest only when it left every value of the state as it found it except the ring positions, with every ring holding one
 * value throughout, and gave a constant output; from such a state the same block gives the same output and the same
 * state again, so a skipped block puts out that constant and moves the ring positions as that block did. Tails play
 * out in full first (a ringing filter or a fading envelope changes the state, so it isn't a rest). Tested every 8th
 * quiet block (a copy of the state to compare); a sound, a turn or a push ends the rest at once */
#define WF_IDX 5                                        /* the ring positions: ui, di, dri, ri, wdi */
typedef struct { uint8_t ok, n, path, kb; int16_t vl, vr, cl, cr; int16_t d[2][WF_IDX]; wf_params pp;
                 int16_t kw[8], lo[4], hi[4]; } wf_rest;   /* kb, kw, lo, hi (0.23): the BYPASS flag, the words and the range
                                                      * table the rest was found with, for light() */
static wf_rest rest[3];
#ifdef OP1_HOST
#define REST_COUNT() (host_rest_skips++)
#else
#define REST_COUNT() ((void)0)
#endif
static wf_state rest_snap[2];
#if defined(__GNUC__) && !defined(__clang__)
#define WF_NLD __attribute__((optimize("no-tree-loop-distribute-patterns")))   /* no memcpy / memset calls */
#else
#define WF_NLD
#endif
static WF_NLD int blk_const(const int16_t *b, int16_t *v)
{
    const int16_t a = b[0];
    for (int i = 1; i < WF_BLOCK; i++) if (b[i] != a) return 0;
    *v = a; return 1;
}
static WF_NLD int ring_const(const int16_t *a, int n) { for (int i = 1; i < n; i++) if (a[i] != a[0]) return 0; return 1; }
static int *idx_of(wf_state *s, int i) { return i == 0 ? &s->ui : i == 1 ? &s->di : i == 2 ? &s->dri : i == 3 ? &s->ri : &s->wdi; }
static const int IDX_MASK[WF_IDX] = { 15, 15, 15, 511, 15 };
static WF_NLD void snap(wf_state *d, const wf_state *s)
{
    const uint32_t *a = (const uint32_t *)s; uint32_t *b = (uint32_t *)d;
    for (unsigned i = 0; i < sizeof *s / 4; i++) b[i] = a[i];
}
static WF_NLD int at_rest(wf_state *now, wf_state *was, int16_t *d)   /* was: the copy before the block (its ring
                                                      * positions are set to now's while comparing, then the moves kept;
                                                      * and env2, but WHINE's, which only WHINE reads: a skipped block
                                                      * steps it as a rendered one does, wf_env2_step) */
{
#ifndef WF_NO_WGATE
    if (now->model != WF_M_WHINE || (wf_whine_shut(was) && wf_whine_shut(now))) was->env2 = now->env2;   /* (0.22) WHINE's
                                                      * too once its gate is shut at both ends of the block (and so in
                                                      * every block after it while the input stays) */
#else
    if (now->model != WF_M_WHINE) was->env2 = now->env2;
#endif
    if (!ring_const(now->up, 32) || !ring_const(now->dn, 64) || !ring_const(now->dry, 32) || !ring_const(now->ring, 512)
        || !ring_const(now->wd, 32)) return 0;
    for (int i = 0; i < WF_IDX; i++) { d[i] = (int16_t)((*idx_of(now, i) - *idx_of(was, i)) & IDX_MASK[i]); *idx_of(was, i) = *idx_of(now, i); }
    const uint32_t *a = (const uint32_t *)now, *b = (const uint32_t *)was;
    for (unsigned i = 0; i < sizeof *now / 4; i++) if (a[i] != b[i]) return 0;
    return 1;
}
static WF_NLD int same_pp(const wf_params *a, const wf_params *b)
{
    const uint32_t *x = (const uint32_t *)a, *y = (const uint32_t *)b;
    for (unsigned i = 0; i < sizeof *a / 4; i++) if (x[i] != y[i]) return 0;
    return 1;
}
#endif

/* BYPASS asleep (0.22, Tim: "Bypass should stop the signal and all the math"): once BYPASS's 12 ms fade to the input
 * is done on every chain of the position, Woof renders nothing: the input goes out as it came. Letting go wakes it fresh
 * (wf_init: no tail kept going underneath) at the fully bypassed end of the fade, so it fades in from the input again,
 * 12 ms, click-free. The scope, the dog and the meter keep following the sound (now the input) */
static uint8_t asleep[3];

static void fx_init(int pos)
{
    pos = (int)((unsigned)pos % 3u);                  /* (0.18) unsigned: a multiply, not ___modsi3 (pos >= 0) */
    asleep[pos] = 0;
    op1_fx_page[pos][3] = 0;                          /* (0.22) BYPASS starts off: the push flag is the position's, and
                                                      * another FX there (Bitsy's orange latch) could leave it set: lit
                                                      * BYPASS in Tim's photo 9 without a push. Not saved anyway */
    wf_state *const s0 = claim(pos);                  /* (0.21) through the claimed copy, as render */
    wf_init(s0);
    if (pos == OP1_FX_MASTER) wf_init(s0 + 1);
}

/* a page-1 word as 0..32767 (op1_fx_param_q15), remembered per position and knob (0.18): its division only when the word
 * or the range table under it (op1_plugin.h, filled at boot) changes, not 4 a block. The audio thread's alone */
static int32_t param_q15(int pos, const int16_t *k, int i)
{
#ifdef OP1_HOST
    (void)pos; return op1_fx_param_q15(k, i);
#else
    static int16_t kw[3][4], klo[3][4], khi[3][4]; static int32_t kv[3][4]; static uint8_t kok[3][4];
    const int16_t *rg = (const int16_t *)(0x01DE5C50 + 5 * 0x30 + i * 6);   /* op1_fx_param_q15's table */
    const int16_t w = k[i], lo = rg[0], hi = rg[1];
    if (!kok[pos][i] || w != kw[pos][i] || lo != klo[pos][i] || hi != khi[pos][i]) {
        kw[pos][i] = w; klo[pos][i] = lo; khi[pos][i] = hi; kv[pos][i] = op1_fx_param_q15(k, i); kok[pos][i] = 1;
    }
    return kv[pos][i];
#endif
}

static void decode(wf_params *pp, int pos, const int16_t *k)
{
    pp->model = wf_step(param_q15(pos, k, 0), WF_MODELS);
    pp->drive = param_q15(pos, k, 1);
    pp->tone = param_q15(pos, k, 2);
    pp->mix = param_q15(pos, k, 3);
    pp->lowcut = wf_step(k[5], WF_LOWCUTS);
    pp->highcut = wf_step(k[6], WF_HIGHCUTS);
    pp->comp = wf_comp_of(k[7]);
#ifdef WF_PROBE                                         /* the probe build: COMP's tens pick WHINE's variant, no compression */
    pp->probe = pp->comp / 10; pp->comp = 0;
#endif
    pp->out = wf_level_of(k[7]);
    pp->fat = 0;
    pp->bypass = op1_fx_page[pos][3] != 0;
}

static __attribute__((noinline)) void run_full(int pos, int16_t *l, int16_t *r, const int16_t *p, uint32_t cpu0)
{
#ifdef WF_PROBE
    probe_extra = 0;
#endif
    (void)cpu0;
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
    wf_state *const s0 = claim(pos), *const s1 = s0 + 1;   /* (0.21) this call's chains (s1: the master's right) */
#if !defined(WF_NO_L1TAB)
    wf_tabs = pos != OP1_FX_MASTER && s0 != &chain[pos] ? (const wf_tab *)(const void *)(s0 + 1) : 0;   /* (0.24) */
#endif
    if (asleep[pos] && !pp.bypass) {                    /* (0.22) BYPASS let go: wake fresh, at the bypassed end of the fade */
        wf_init(s0); s0->byp = 4096;
        if (pos == OP1_FX_MASTER) { wf_init(s1); s1->byp = 4096; }
        asleep[pos] = 0;
    }
    const int sleeping = asleep[pos];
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
    /* the master (0.12): two chains, one per side, in the one call kennel times (193,000 cycles a block, else it mutes
     * Woof; Tim at 0.11: BARK and WHINE were muted). Those two, and any model this call has caught near that, run the
     * drive once, on both sides' mix, and each side keeps its own dry sound, cuts, COMP and LEVEL */
    if (sleeping) {                                     /* (0.22) asleep: the input as it came, no work */
        wf_st.near[pos] = 0;
#ifndef WF_NO_REST
        rest[pos].ok = 0;
#endif
    } else {
#ifndef WF_NO_REST
    /* the path this block takes: 0 passed through (too slow), 1 the master's one drive, 2 its two, 3 a track */
    const int path = wf_st.too_slow[pos][pp.model] ? 0 : !r ? 3
                   : (pp.model == WF_M_AMP || pp.model == WF_M_WHINE || wf_st.one_drive[pp.model]) ? 1 : 2;
    int16_t vl, vr = 0;
    const int quiet = path && blk_const(l, &vl) && (!r || blk_const(r, &vr));
    wf_rest *const R = &rest[pos];
    const int nch = r ? 2 : 1;
    int test = 0;
    if (quiet && R->ok && vl == R->vl && vr == R->vr && path == R->path && same_pp(&pp, &R->pp)) {
        for (int c = 0; c < nch; c++) {                 /* at rest: the block's ring moves, its constant output */
            wf_state *s = (c ? s1 : s0);
            for (int i = 0; i < WF_IDX; i++) *idx_of(s, i) = (*idx_of(s, i) + R->d[c][i]) & IDX_MASK[i];
#ifndef WF_NO_WGATE
            wf_env2_step(s);                            /* (0.22) WHINE's moves too (a rest with it still is the same) */
#else
            if (s->model != WF_M_WHINE) wf_env2_step(s);
#endif
        }
        for (int i = 0; i < WF_BLOCK; i++) l[i] = R->cl;
        if (r) for (int i = 0; i < WF_BLOCK; i++) r[i] = R->cr;
        wf_st.near[pos] = 0; REST_COUNT();
    } else {
    R->ok = 0;
    if (quiet && !(++R->n & 7)) { test = 1; for (int c = 0; c < nch; c++) snap(&rest_snap[c], (c ? s1 : s0)); }
#endif
    if (wf_st.too_slow[pos][pp.model]) {
        /* near the limit even so: this model passes the sound through as it came here (the header lights BYPASS),
         * rather than kennel muting Woof and putting the filter in its place (0.14: on every position) */
    } else if (r && (pp.model == WF_M_AMP || pp.model == WF_M_WHINE || wf_st.one_drive[pp.model])) {
        int16_t mid[WF_BLOCK];
        int32_t wet[WF_BLOCK];
        const uint32_t c0 = wf_cycles();
        for (int i = 0; i < WF_BLOCK; i++) mid[i] = (int16_t)((l[i] + r[i]) >> 1);
        wf_render_x(s0, &pp, l, mid, wet, 0);
        wf_render_x(s1, &pp, r, 0, 0, wet);
        uint32_t c = wf_cycles() - c0; HOST_COST(c, 0);
        near_limit(pos, c, &wf_st.too_slow[pos][pp.model]);
    } else if (r) {
        const uint32_t c0 = wf_cycles();
        wf_render(s0, &pp, l);
        wf_render(s1, &pp, r);
        uint32_t c = wf_cycles() - c0; HOST_COST(c, 1);
        near_limit(pos, c, &wf_st.one_drive[pp.model]);    /* from now on, one drive */
    } else {                                            /* a synth or drum track: one chain, the same limit */
#ifdef WF_PROBE
        static int16_t probe_in[WF_BLOCK];
        if (pp.probe == 7) for (int i = 0; i < WF_BLOCK; i++) probe_in[i] = l[i];   /* (every block: cheap) */
#endif
        const uint32_t c0 = wf_cycles();
        wf_render(s0, &pp, l);
#ifdef WF_PROBE
        static uint8_t probe_tw;
        if (pp.probe == 7 && (++probe_tw & 1)) {        /* the probe's "twice": the same block again, warm, on a copy of
                                                         * the state and input, thrown away (the sound is the first's).
                                                         * Every other block, so kennel's 64 over its limit in a row can't
                                                         * mute Woof. (0.23) The copy sits in L1 beside the state, as the
                                                         * first pass's does; the pass is timed alone for the readout and
                                                         * left out of the block's count and the step-down's */
            static wf_state warm_sd; static int16_t win_sd[WF_BLOCK];
            const uint32_t t0 = wf_cycles();
            wf_state *const warm = &warm_sd;            /* (0.24) in SDRAM again: WHINE's tables have the room after the
                                                         * state, so twice's warm pass is cold on its state (not comparable
                                                         * with 0.23's w) */
            int16_t *const win = win_sd;
            for (int i = 0; i < WF_BLOCK; i++) win[i] = probe_in[i];
            const uint32_t *a = (const uint32_t *)(const void *)s0; uint32_t *b = (uint32_t *)(void *)warm;
            for (unsigned i = 0; i < sizeof(wf_state) / 4u; i++) b[i] = a[i];
            const uint32_t t1 = wf_cycles();
            wf_render(warm, &pp, win);
            const uint32_t t2 = wf_cycles();
            warm_sum += t2 - t1; warm_n++;
            probe_extra = t2 - t0;
        }
#endif
        uint32_t c = wf_cycles() - c0;
#ifdef WF_PROBE
        c -= probe_extra;
#endif
        HOST_COST(c, 2);
        near_limit(pos, c, &wf_st.too_slow[pos][pp.model]);
    }
#ifndef WF_NO_REST
    if (test) {                                         /* was it a rest? */
        int16_t cl, cr = 0;
        int ok = blk_const(l, &cl) && (!r || blk_const(r, &cr));
        for (int c = 0; ok && c < nch; c++) ok = at_rest((c ? s1 : s0), &rest_snap[c], R->d[c]);
        if (ok) {
            R->ok = 1; R->path = (uint8_t)path; R->vl = vl; R->vr = vr; R->cl = cl; R->cr = cr; R->pp = pp;
            R->kb = (uint8_t)pp.bypass; for (int i = 0; i < 8; i++) R->kw[i] = k[i];
#ifndef OP1_HOST
            for (int i = 0; i < 4; i++) { const int16_t *rg = (const int16_t *)(0x01DE5C50 + 5 * 0x30 + i * 6); R->lo[i] = rg[0]; R->hi[i] = rg[1]; }
#endif
        }
    }
    }
#endif
    if (pp.bypass && s0->byp >= 4096 && (pos != OP1_FX_MASTER || s1->byp >= 4096)) asleep[pos] = 1;   /* (0.22) faded out */
    }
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
#ifdef WF_CPU
    if (shown) {                                        /* the setting: the position, BYPASS and the eight words played */
        uint32_t who = (uint32_t)pos * 2u + (uint32_t)pp.bypass;
        for (int i = 0; i < 8; i++) who = who * 31u + (uint16_t)k[i];
#ifdef WF_PROBE
        cpu_note(who, wf_cycles() - cpu0 - probe_extra);
#else
        cpu_note(who, wf_cycles() - cpu0);
#endif
    }
#endif
}

/* (0.23) the blocks with nothing to work out: BYPASS asleep (0.22), or a rest (0.20) found with the same words, BYPASS
 * flag and range table under a constant input. They are what a block of run_full() would do in that case, to the bit,
 * in a short function of their own: on the OP-1 a bypassed block of 0.22 cost ~12k (Tim's photo) for ~2k of
 * instructions, the rest cache misses (run_full() is 2.5 KB of code, and the other plugins and the firmware push it and
 * its data out between blocks). Asleep it touches neither the state nor the knobs. The scope and the dog are fed only
 * while Woof's page is drawn (0.4 s since its last frame); the meter always. 0: not such a block, run_full() does it.
 * (Latched by Shift: always run_full()) */
#ifndef WF_NO_LIGHT
#ifdef OP1_HOST
uint32_t host_light;                                    /* the tests' count of blocks light() did */
#define LIGHT_COUNT() (host_light++)
#else
#define LIGHT_COUNT() ((void)0)
#endif
static __attribute__((noinline)) int light(int pos, int16_t *l, int16_t *r, const int16_t *p)
{
    if (wf_st.latch && wf_st.latch_pos == pos) return 0;
    const int byp = op1_fx_page[pos][3] != 0;
    int32_t ip, pk;                                     /* the input's peak (the dog), the output's (the meter) */
    int16_t vl = 0, vr = 0, cl = 0, cr = 0;
    (void)vr; (void)cr; (void)p;
    if (asleep[pos] && !byp) return 0;                 /* BYPASS let go: run_full() wakes it fresh */
    const int sleep = asleep[pos];
    if (sleep) {                                        /* the input goes out as it came */
#ifndef WF_NO_REST
        rest[pos].ok = 0;
#endif
        pk = 0;
        for (int i = 0; i < WF_BLOCK; i++) {
            int32_t a = l[i] < 0 ? -l[i] : l[i];
            if (r) { const int32_t c = r[i] < 0 ? -r[i] : r[i]; if (c > a) a = c; }
            if (a > pk) pk = a;
        }
        ip = pk;
    } else {
#ifdef WF_NO_REST
        return 0;
#else
        wf_rest *const R = &rest[pos];
        if (!R->ok || R->kb != byp || (R->path == 3) != !r) return 0;
        for (int i = 0; i < 8; i++) if (p[i] != R->kw[i]) return 0;
#ifndef OP1_HOST
        for (int i = 0; i < 4; i++) { const int16_t *rg = (const int16_t *)(0x01DE5C50 + 5 * 0x30 + i * 6); if (rg[0] != R->lo[i] || rg[1] != R->hi[i]) return 0; }
#endif
        if (!blk_const(l, &vl) || vl != R->vl || (r && (!blk_const(r, &vr) || vr != R->vr))) return 0;
        wf_state *const s0 = claim(pos);
        for (int c = 0; c < (r ? 2 : 1); c++) {         /* the block's ring moves, as run_full()'s rest */
            wf_state *s = s0 + c;
            for (int i = 0; i < WF_IDX; i++) *idx_of(s, i) = (*idx_of(s, i) + R->d[c][i]) & IDX_MASK[i];
#ifndef WF_NO_WGATE
            wf_env2_step(s);
#else
            if (s->model != WF_M_WHINE) wf_env2_step(s);
#endif
        }
        cl = R->cl; cr = R->cr;
        for (int i = 0; i < WF_BLOCK; i++) l[i] = cl;
        if (r) for (int i = 0; i < WF_BLOCK; i++) r[i] = cr;
        { const int32_t a = vl < 0 ? -vl : vl, c = vr < 0 ? -vr : vr; ip = a > c ? a : c; }
        { const int32_t a = cl < 0 ? -cl : cl, c = cr < 0 ? -cr : cr; pk = a > c ? a : c; }
        REST_COUNT();
#endif
    }
    op1_fx_wrap[pos][0] = WF_MODELS;
    wf_st.near[pos] = 0;
    const uint32_t b = wf_st.blocks[pos];
    if (pos == op1_fx_screen_pos() % 3 && b - wf_st.drawn <= WF_AWAY) {   /* the page is on screen */
        const uint16_t wi = wf_st.sc_wi;
        if (sleep) for (int i = 0; i < WF_BLOCK; i += 2) { const int16_t v = l[i]; wf_st.sc_in[(wi + i / 2) & (WF_SCOPE - 1)] = v; wf_st.sc_out[(wi + i / 2) & (WF_SCOPE - 1)] = v; }
        else for (int i = 0; i < WF_BLOCK / 2; i++) { wf_st.sc_in[(wi + i) & (WF_SCOPE - 1)] = vl; wf_st.sc_out[(wi + i) & (WF_SCOPE - 1)] = cl; }
        wf_st.sc_wi = (uint16_t)((wi + WF_BLOCK / 2) & (WF_SCOPE - 1));
        const int32_t fall = (wf_st.in_env * WF_ENV_REL) >> 15;
        wf_st.in_env = ip > fall ? ip : fall;
    }
    volatile int16_t *m = op1_fx_meter(pos);
    const int32_t mv = (*m * 0xfe00) >> 16;
    *m = (int16_t)(pk > mv ? pk : mv);
    wf_st.blocks[pos] = b + 1;
    LIGHT_COUNT();
    return 1;
}
#endif

static void run(int pos, int16_t *l, int16_t *r, const int16_t *p)
{
#ifdef WF_CPU
    const uint32_t cpu0 = wf_cycles();
#else
    const uint32_t cpu0 = 0;
#endif
    pos = (int)((unsigned)pos % 3u);                  /* (0.18) unsigned: a multiply, not ___modsi3 (pos >= 0) */
#ifndef WF_NO_LIGHT
    if (light(pos, l, r, p)) {
#ifdef WF_CPU
        if (pos == op1_fx_screen_pos() % 3) {
            uint32_t who = (uint32_t)pos * 2u + (uint32_t)(op1_fx_page[pos][3] != 0);
            for (int i = 0; i < 8; i++) who = who * 31u + (uint16_t)p[i];
            cpu_note(who, wf_cycles() - cpu0);
        }
#endif
        return;
    }
#endif
    run_full(pos, l, r, p, cpu0);
}

static void mono(int pos, int16_t *buf, const int16_t *p) { run(pos, buf, 0, p); }
static void stereo(int pos, int16_t *l, int16_t *r, const int16_t *p) { run(pos, l, r, p); }
const op1_fx_stereo_t WF_FX_SYM = {
    { fx_init, mono, { OP1_FX_STEPS(WF_MODELS), OP1_PRESS_NONE, OP1_PRESS_NONE, OP1_PRESS_LATCH } }, stereo };
