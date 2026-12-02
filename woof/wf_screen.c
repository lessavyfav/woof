/* WOOF: the screen (GUI thread), in Sketch+'s layout (Tim, 2026-12-01: one row of the four encoders, Shift swaps it):
 *   WOOF at the top left, size 12 at (8, 5); then what the push toggles, bright while on: BYPASS (orange's push, 0.4;
 *     0.1 .. 0.3 had it on green and FAT on white) in orange where Heaven's Gates has its orange SETTINGS, <PUSH in
 *     dark grey ending at the window's right edge
 *   the canvas, y 20 .. 103: Tim's dog goes here (to come); for now a speech bubble with the live waveform in it, the
 *     output over the input (dim), triggered on the input's rising zero crossing and scaled to fill the bubble
 *   the row of the four encoders in its box (names 113, values 128, box 107 .. 143): MODEL, DRIVE, TONE (a percentage,
 *     WHINE's too: Tim at 0.3, rather than its resonance in Hz; BITE: OP, the operator and how deep), MIX; with Shift held or latched: LOW CUT, HIGH CUT,
 *     COMP, LEVEL
 *   "fx off" over a veil while the effect doesn't run (as PLATE's)
 * The Shift latch (Sketch+ / Heaven's Gates; an FX gets no keys, so it's watched from here): Shift pressed and let go
 * within 250 ms, nothing turned meanwhile, latches the Shift row; another tap lets go, and so does leaving the page.
 * While latched a page-1 turn is turned back and becomes a step of that knob's Shift value; render plays the page-1
 * words as the latch froze them, so the sound never hears the turn. Pushes ignore the latch (the core's).
 * On the master it keeps R246's M1 / M2 memory records in step with the words (mem_sync, as Heaven's Gates' FX).
 * Copyright (C) 2026 the WOOF authors. GPL-3.0-or-later with the OP-1 firmware permission. */
#include "op1_plugin.h"
#include "op1_synth.h"
#include "seq/seq_text.h"
#include "wf_dsp.h"
#include "wf_fx.h"
#pragma GCC push_options
#pragma GCC optimize("Os")                             /* GUI code: size, not speed */

static const uint8_t C_WHITE[4] = { 0xFF, 0xFF, 0xFF, 0xFF }, C_BLUE[4] = { 0x69, 0x8E, 0xFF, 0xFF },
    C_GREEN[4] = { 0x00, 0xED, 0x95, 0xFF }, C_LGREY[4] = { 0xB0, 0xB0, 0xBC, 0xFF }, C_ORANGE[4] = { 0xFF, 0x5B, 0x37, 0xFF },
    C_LEAK[4] = { 0x36, 0x4B, 0x92, 0xFF }, D_LGREY[4] = { 0x48, 0x48, 0x4F, 0xFF },
    D_ORANGE[4] = { 0x6A, 0x2A, 0x1E, 0xFF }, C_VEIL[4] = { 0x00, 0x00, 0x00, 0x5A };
static const uint8_t *const BRIGHT[4] = { C_BLUE, C_GREEN, C_LGREY, C_ORANGE };

/* geometry (screen units) */
static const int16_t COL_X[4] = { 14, 99, 183, 268 };   /* the encoder columns, as Sketch+ and Heaven's Gates */
#define ROW_Y0 113                                      /* names */
#define ROW_Y1 128                                      /* values */
#define BOX_Y0 OP1_Q10(107)
#define BOX_Y1 OP1_Q10(143)
#define BX0 96                                          /* the bubble (until the dog): x 96 .. 308, y 26 .. 86 */
#define BX1 308
#define BY0 26
#define BY1 86
#define BK 6                                            /* its corners cut 6 units */
#define SX0 (BX0 + 5)                                   /* the waveform inside it */
#define SX1 (BX1 - 5)
#define SYC ((BY0 + BY1) / 2)
#define SYH ((BY1 - BY0) / 2 - 5)
#define NSHOW 352                                       /* 16 ms of the ring (every 2nd sample) across the bubble */
#define T_TITLE 16                                      /* FX OFF */

/* text in the OP-1's own font (firmware text objects, as Sketch+): each slot keeps its place, size and colour from its
 * first use, its string is set only when it changes; the font draws lowercase codes as capitals, so strings are folded
 * to lowercase. A column's name and value keep their colour on both rows, so one slot each serves both. Host builds
 * (the preview) log them instead. */
enum { S_TITLE, S_BYP, S_BYP_D, S_LT, S_PUSH, S_NAME0, S_VAL0 = S_NAME0 + 4, S_OFF = S_VAL0 + 4, NSLOTS };
#ifdef OP1_HOST
void host_text(int x, int y, int size, int align, const char *s, const uint8_t *c);
#else
static uint32_t tobj[NSLOTS][OP1_TEXT_SIZE / 4];
static uint8_t tmade[NSLOTS];
static char tcache[NSLOTS][16];
static const int32_t ident[9] = { 1024, 0, 0, 0, 1024, 0, 0, 0, 1024 };
#endif
static void ntext(void *r, int slot, int x, int y, int size, int align, const char *s, const uint8_t *c)
{
    char b[16]; int n = 0;
    for (; s[n] && n < 15; n++) b[n] = (char)(s[n] >= 'A' && s[n] <= 'Z' ? s[n] + 32 : s[n]);
    b[n] = 0;
    if (!n || slot >= NSLOTS) return;
#ifdef OP1_HOST
    (void)r; (void)slot; host_text(x, y, size, align, b, c);
#else
    if (!tmade[slot]) { op1_text_ctor_a(tobj[slot], OP1_Q10(x), y, size, c, align); tmade[slot] = 1; }
    int same = 1;                                       /* compare and keep in one loop (a plain copy loop becomes a */
    for (int i = 0; i <= n; i++) if (tcache[slot][i] != b[i]) { tcache[slot][i] = b[i]; same = 0; }   /* memcpy call) */
    if (!same) op1_text_set(tobj[slot], tcache[slot]);
    op1_text_draw(tobj[slot], r, ident);
#endif
}

static int32_t s_scale, s_xoff;                         /* the running panel: units x scale = device px (Q10) */
static int px_of(int32_t xq10) { return (int)((xq10 * s_scale / 1024 + s_xoff) >> 10); }
static int32_t ux(int px) { return sq_unit((int32_t)px << 10, 1); }

/* a thin box with cut corners (1 px lines), as Sketch+'s label box */
static void box(void *r, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t k, const uint8_t *c)
{
    sq_linemin(r, x0 + k, y0, x1 - k, y0, 1024, c, 1); sq_linemin(r, x0 + k, y1, x1 - k, y1, 1024, c, 1);
    sq_linemin(r, x0, y0 + k, x0, y1 - k, 1024, c, 1); sq_linemin(r, x1, y0 + k, x1, y1 - k, 1024, c, 1);
    sq_rline(r, x0, y0 + k, x0 + k, y0, 1024, c); sq_rline(r, x1 - k, y0, x1, y0 + k, 1024, c);
    sq_rline(r, x1, y1 - k, x1 - k, y1, 1024, c); sq_rline(r, x0 + k, y1, x0, y1 - k, 1024, c);
}

/* the bubble and its tail (pointing down left, where the dog's mouth will be) */
static void bubble(void *r)
{
    const int32_t x0 = OP1_Q10(BX0), x1 = OP1_Q10(BX1), y0 = OP1_Q10(BY0), y1 = OP1_Q10(BY1), k = OP1_Q10(BK);
    const int32_t ta = OP1_Q10(BX0 + 14), tb = OP1_Q10(BX0 + 30), tx = OP1_Q10(BX0 - 14), ty = OP1_Q10(BY1 + 11);
    sq_linemin(r, x0 + k, y0, x1 - k, y0, 1024, C_LGREY, 1);
    sq_linemin(r, x0, y0 + k, x0, y1 - k, 1024, C_LGREY, 1); sq_linemin(r, x1, y0 + k, x1, y1 - k, 1024, C_LGREY, 1);
    sq_linemin(r, x0 + k, y1, ta, y1, 1024, C_LGREY, 1); sq_linemin(r, tb, y1, x1 - k, y1, 1024, C_LGREY, 1);
    sq_rline(r, x0, y0 + k, x0 + k, y0, 1024, C_LGREY); sq_rline(r, x1 - k, y0, x1, y0 + k, 1024, C_LGREY);
    sq_rline(r, x1, y1 - k, x1 - k, y1, 1024, C_LGREY); sq_rline(r, x0 + k, y1, x0, y1 - k, 1024, C_LGREY);
    sq_rline(r, ta, y1, tx, ty, 1024, C_LGREY); sq_rline(r, tx, ty, tb, y1, 1024, C_LGREY);
}

/* the waveform in the bubble: a snapshot of the ring, the latest rising zero crossing of the input that leaves NSHOW
 * samples after it, the output's columns over the input's (dim), scaled so the louder fills the bubble (the scale
 * follows a peak that falls a sixteenth a frame, so it doesn't jump) */
static int16_t s_in[WF_SCOPE], s_out[WF_SCOPE];
static int32_t s_pk = 4096;
static void scope(void *r)
{
    const unsigned wi = wf_st.sc_wi;
    for (int i = 0; i < WF_SCOPE; i++) { s_in[i] = wf_st.sc_in[(wi + i) & (WF_SCOPE - 1)]; s_out[i] = wf_st.sc_out[(wi + i) & (WF_SCOPE - 1)]; }
    int t0 = WF_SCOPE - NSHOW;
    for (int i = WF_SCOPE - NSHOW; i > 0; i--) if (s_in[i - 1] < 0 && s_in[i] >= 0) { t0 = i; break; }
    int32_t pk = 0;
    for (int i = t0; i < t0 + NSHOW; i++) {
        const int32_t a = s_in[i] < 0 ? -s_in[i] : s_in[i], b = s_out[i] < 0 ? -s_out[i] : s_out[i];
        if (a > pk) pk = a;
        if (b > pk) pk = b;
    }
    s_pk = pk > s_pk ? pk : s_pk - (s_pk >> 4);
    if (s_pk < 1024) s_pk = 1024;
    const int32_t yc = OP1_Q10(SYC), h = OP1_Q10(SYH);
    const int p0 = px_of(OP1_Q10(SX0)), p1 = px_of(OP1_Q10(SX1)), wide = op1_gfx_heavy() ? 2 : 1;   /* a slow frame: 2 px */
    for (int px = p0; px < p1; px += wide) {
        const int j = t0 + (px - p0) * NSHOW / (p1 - p0);
        int32_t a = s_in[j] * h / s_pk, b = s_out[j] * h / s_pk;
        if (a > h) a = h;
        if (a < -h) a = -h;
        if (b > h) b = h;
        if (b < -h) b = -h;
        const int32_t x0 = ux(px), x1 = ux(px + wide);
        sq_vbar(r, x0, yc - (a > 0 ? a : 0), x1, yc - (a < 0 ? a : 0), C_LEAK);
        sq_vbar(r, x0, yc - (b > 0 ? b : 0), x1, yc - (b < 0 ? b : 0), C_BLUE);
    }
}

static char *pct(char *p, int32_t q) { p = sq_num(p, (uint32_t)((q * 100 + 16383) >> 15), 1); return sq_cat(p, "%"); }
static const char *const model_name[WF_MODELS] = { "ruff", "growl", "bark", "snarl", "howl", "whine", "bite" };
static const char *const lowcut_name[WF_LOWCUTS] = { "off", "20 hz", "30 hz", "40 hz", "60 hz", "80 hz", "100 hz", "150 hz",
    "200 hz", "300 hz", "400 hz", "600 hz" };
static const char *const highcut_name[WF_HIGHCUTS] = { "1k", "1.5k", "2k", "3k", "4k", "5k", "6k", "8k", "10k", "12k", "16k", "off" };
static void tone_text(char *v, int model, int32_t t)
{
    if (model == WF_M_BITE) {                           /* the operator's zone and how far into it (wf_dsp.c) */
        static const char *const op[3] = { "and ", "xor ", "or " };
        const int32_t t3 = t * 3, zone = t3 >> 15;
        pct(sq_cat(v, op[zone]), t3 - (zone << 15)); return;
    }
    pct(v, t);
}
static void level_text(char *v, int i)
{
    const int db = i - 24;
    char *p = db > 0 ? sq_cat(v, "+") : db < 0 ? sq_cat(v, "-") : v;
    p = sq_num(p, (uint32_t)(db < 0 ? -db : db), 1); sq_cat(p, " db");
}

static void screen_init(void *scr)
{
    (void)scr;
    const op1_fx_t *fx = &FX_woof.mono;
    op1_fx_shift(fx, 0, WF_LOWCUTS);                    /* Shift + blue: LOW CUT, word 5, 12 steps */
    op1_fx_shift(fx, 1, WF_HIGHCUTS);                   /* Shift + green: HIGH CUT, word 6, 12 steps */
    op1_fx_shift(fx, 2, WF_COMP_N);                     /* Shift + white: COMP 0..100 %, word 7 bits 0..6 */
    op1_fx_shift(fx, 3, WF_LEVEL_N);                    /* Shift + orange: LEVEL -24..+12 dB, word 7 bits 8..14 */
}

/* Memorize (master): R246's M1 / M2 records kept in step with the live words, as Heaven's Gates' FX (hg_screen.c,
 * which has the whole story: kennel's turns, and ours here, write the live words directly, so they never reach a
 * record, and R246's next own turn would put them back). Word 7's bit 7 (0.1 .. 0.3's FAT) is kept the same in every record of
 * this effect, so an M press never reads as a push. Interrupts are off meanwhile (R246's KeyHandler is another thread). */
#ifdef OP1_HOST
extern uint8_t host_r246_mem[0x100];
#define R246_MEM ((volatile uint8_t *)host_r246_mem)
static uint32_t irq_off(void) { return 0; }
static void irq_on(uint32_t m) { (void)m; }
#else
#define R246_MEM ((volatile uint8_t *)0x01AAD5D8)
static uint32_t irq_off(void) { uint32_t m; __asm__ volatile ("cli %0;" : "=d"(m)); return m; }
static void irq_on(uint32_t m) { __asm__ volatile ("sti %0;" : : "d"(m)); }
#endif
#define MEM_SLOT 0x00                                  /* int: the slot in use (0x01AAD5D8) */
#define MEM_LIT  0x04                                  /* u8 each: M1, M2 lit */
#define MEM_REC  0x6C                                  /* the slots' records (0x01AAD644), 24 bytes apart */
#define MEM_NOW  0x9C                                  /* the current record (0x01AAD674) */
#define MEM_BASE 0xB4                                  /* the slots' base records (0x01AAD68C): only bit 7 is kept */
#define MEM_MFX  2                                     /* the master FX section */
static volatile int16_t *rec_w(volatile uint8_t *r) { return (volatile int16_t *)(r + 6); }
static int rec_ours(volatile uint8_t *r, const int16_t *w)
{
    return *(volatile int32_t *)r == MEM_MFX && r[4] && rec_w(r)[4] == w[4];
}
static int16_t m_live[8], m_rec[8];
static uint8_t m_ok, m_slot;
static void mem_sync(int16_t *w)
{
    volatile uint8_t *m = R246_MEM;
    const uint32_t irq = irq_off();
    const int s = *(volatile int32_t *)(m + MEM_SLOT) & 1;
    if ((!m[MEM_LIT] && !m[MEM_LIT + 1]) || (uint16_t)(w[4] - OP1_ENGINE_MAGIC) > 255) {   /* no memory lit (R246's */
        m_ok = 0; irq_on(irq); return;                 /* test too): the live words are the sound */
    }
    volatile uint8_t *now = m + MEM_NOW, *rec = m + MEM_REC + 24 * s;
    volatile int16_t *nw = rec_w(now);
    const int mine = rec_ours(now, w);
    int same = mine, live_moved = 0, rec_moved = !m_ok || s != m_slot;
    for (int i = 0; i < 8; i++) {
        if (i == 4) continue;
        if (mine && nw[i] != w[i]) same = 0;
        if (w[i] != m_live[i]) live_moved = 1;
        if (mine && nw[i] != m_rec[i]) rec_moved = 1;
    }
    if (!m_ok) live_moved = mine;                      /* a first look: a record of this effect that differs is pushed */
    if (!same) {
        if (mine && rec_moved && m_ok) {               /* R246 moved the record: the live words follow */
            for (int i = 0; i < 8; i++) if (i != 4) w[i] = i == 7 ? (int16_t)(nw[i] & 0x7FFF) : nw[i];
        } else if (live_moved) {                       /* kennel (or the latch) moved the live words: into the records */
            if (!mine) { *(volatile int32_t *)now = MEM_MFX; now[4] = 1; nw[4] = w[4]; }
            for (int i = 0; i < 8; i++) if (i != 4) nw[i] = w[i];
            now[5] = 1;                                /* changed: R246 commits it at the next M press */
            for (int b = 0; b < 22; b++) rec[b] = now[b];   /* the lit slot's record, as R246's turn copies it */
        }
    }
    volatile uint8_t *const all[5] = { now, m + MEM_REC, m + MEM_REC + 24, m + MEM_BASE, m + MEM_BASE + 24 };
    for (int k = 0; k < 5; k++)
        if (rec_ours(all[k], w)) rec_w(all[k])[7] = (int16_t)((rec_w(all[k])[7] & 0x7F7F) | (w[7] & 0x0080));
    for (int i = 0; i < 8; i++) { m_live[i] = w[i]; m_rec[i] = nw[i]; }
    m_ok = 1; m_slot = (uint8_t)s;
    irq_on(irq);
}

/* the Shift latch. A tap: Shift down and up within WF_TAP blocks, no word changed meanwhile (a Shift + turn). While
 * latched and Shift isn't held, a page-1 word that moved is put back, and the move becomes steps of that knob's Shift
 * value: MODEL's own steps (it wraps: the shorter way round); DRIVE, TONE and MIX a step a percent (at least one) */
static uint8_t sh_prev, tap_used;
static uint32_t tap_t0, last_frame;
static int16_t tap_w[8];
static int detents(int k, int16_t from, int16_t to)
{
    int16_t wa[4] = { 0, 0, 0, 0 }, wb[4] = { 0, 0, 0, 0 };
    wa[k] = from; wb[k] = to;                           /* each as word k, through that knob's range */
    const int32_t a = op1_fx_param_q15(wa, k), b = op1_fx_param_q15(wb, k);
    if (k == 0) {
        int d = wf_step(b, WF_MODELS) - wf_step(a, WF_MODELS);
        if (d > WF_MODELS / 2) d -= WF_MODELS;
        if (d < -WF_MODELS / 2) d += WF_MODELS;
        return d;
    }
    const int32_t d = b - a, n = (d < 0 ? -d : d) / 328;
    return d < 0 ? -(n ? n : 1) : (n ? n : 1);
}
static void shift_step(int16_t *w, int k, int d)
{
    if (k < 2) {                                        /* LOW CUT, HIGH CUT: words 5, 6 in 12 steps */
        const int n = k ? WF_HIGHCUTS : WF_LOWCUTS;
        int i = wf_step(w[5 + k], n) + d;
        w[5 + k] = wf_step_word(i < 0 ? 0 : i > n - 1 ? n - 1 : i, n);
        return;
    }
    const uint16_t w7 = (uint16_t)w[7];
    if (k == 2) { int v = wf_comp_of(w[7]) + d; v = v < 0 ? 0 : v > 100 ? 100 : v; w[7] = (int16_t)((w7 & ~0x7Fu) | (unsigned)v); }
    else { int v = wf_level_of(w[7]) + d; v = v < 0 ? 0 : v > WF_LEVEL_N - 1 ? WF_LEVEL_N - 1 : v; w[7] = (int16_t)((w7 & ~0x7F00u) | ((unsigned)v << 8)); }
}
static int latch_frame(int pos, int16_t *w)              /* -> 1 when it moved a word */
{
    const uint32_t now = wf_st.blocks[pos];
    if (now - last_frame > WF_AWAY || wf_st.latch_pos != pos) wf_st.latch = 0;   /* the page was left (or another one) */
    last_frame = now; wf_st.drawn = now;
    const int sh = op1_shift_held(), was = sh_prev;
    sh_prev = (uint8_t)sh;
    if (sh && !was) {                                   /* (read through volatile: a plain copy loop becomes a memcpy call, */
        const volatile int16_t *vw = w;                 /* which the core doesn't export) */
        tap_t0 = now; tap_used = 0; for (int i = 0; i < 8; i++) tap_w[i] = vw[i];
    }
    if (sh) for (int i = 0; i < 8; i++) if (i != 4 && w[i] != tap_w[i]) tap_used = 1;
    if (!sh && was && !tap_used && now - tap_t0 < WF_TAP) {
        if (wf_st.latch) wf_st.latch = 0;
        else { for (int i = 0; i < 4; i++) wf_st.lw[i] = w[i]; wf_st.latch_pos = (uint8_t)pos; wf_st.latch = 1; }
    }
    int moved = 0;
    if (wf_st.latch && !sh)
        for (int k = 0; k < 4; k++)
            if (w[k] != wf_st.lw[k]) { const int d = detents(k, wf_st.lw[k], w[k]); w[k] = wf_st.lw[k]; shift_step(w, k, d); moved = 1; }
    return moved;
}

static uint32_t last_blocks;
static unsigned idle;
static void screen_update(void *scr, int dt)
{
    op1_screen_draw(scr, dt);
    void *r = op1_raster();
    s_scale = op1_dev_scale(); s_xoff = op1_dev_xoff();
    const int pos = op1_fx_screen_pos() % 3;
    int16_t *w = (int16_t *)op1_fx_knobs(pos);
    if (pos == OP1_FX_MASTER) mem_sync(w);
    else m_ok = 0;
    if (latch_frame(pos, w) && pos == OP1_FX_MASTER) mem_sync(w);   /* the lit memory takes the latch's step at once */
    const int sh = op1_shift_held() || wf_st.latch;
    int16_t kn[4];
    op1_fx_knobs_live(kn);
    if (wf_st.latch) for (int i = 0; i < 4; i++) kn[i] = (int16_t)op1_fx_param_q15((const int16_t *)wf_st.lw, i);
    const int model = wf_step(kn[0], WF_MODELS);

    ntext(r, S_TITLE, 8, 5, 12, 0, "woof", C_WHITE);
    {   const int byp = op1_fx_page[pos][3] != 0;
        ntext(r, S_BYP, 191, 6, 11, 0, byp ? "bypass" : "", C_ORANGE);
        ntext(r, S_BYP_D, 191, 6, 11, 0, byp ? "" : "bypass", D_ORANGE);
        ntext(r, S_LT, 275, 7, 11, 0, "<", D_LGREY);    /* a unit low: the font's sits a hair high */
        ntext(r, S_PUSH, 281, 6, 11, 0, "push", D_LGREY); }

    bubble(r);
    scope(r);

    char v[4][12];
    static const char *const names[2][4] = { { "model", "drive", "tone", "mix" }, { "low cut", "high cut", "comp", "level" } };
    if (!sh) {
        sq_cat(v[0], model_name[model]); pct(v[1], kn[1]); tone_text(v[2], model, kn[2]); pct(v[3], kn[3]);
    } else {
        sq_cat(v[0], lowcut_name[wf_step(w[5], WF_LOWCUTS)]); sq_cat(v[1], highcut_name[wf_step(w[6], WF_HIGHCUTS)]);
        { char *p = sq_num(v[2], (uint32_t)wf_comp_of(w[7]), 1); sq_cat(p, "%"); }
        level_text(v[3], wf_level_of(w[7]));
    }
    for (int i = 0; i < 4; i++) {
        ntext(r, S_NAME0 + i, COL_X[i], ROW_Y0, 11, 0, !sh && i == 2 && model == WF_M_BITE ? "op" : names[sh][i], BRIGHT[i]);
        ntext(r, S_VAL0 + i, COL_X[i], ROW_Y1, 11, 0, v[i], BRIGHT[i]);
    }
    box(r, OP1_Q10(7.5), BOX_Y0, OP1_Q10(312.5), BOX_Y1, OP1_Q10(2.5), C_LGREY);

    /* the effect isn't running (switched off): a veil and "fx off", as PLATE's */
    if (wf_st.blocks[pos] == last_blocks) idle++; else idle = 0;
    last_blocks = wf_st.blocks[pos];
    if (idle > 3) {
        sq_veil(r, 0, OP1_Q10(320), 0, OP1_Q10(160), C_VEIL);
        ntext(r, S_OFF, 160, 52, T_TITLE, 1, "fx off", C_WHITE);
    }
}
#pragma GCC pop_options

const op1_screen_t SCREEN_woof = { screen_init, screen_update };
