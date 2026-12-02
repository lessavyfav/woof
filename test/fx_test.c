/* WOOF's effect and screen on the host mock: every model on the demo groove, the master's two sides, BYPASS (orange's push), the
 * Shift values, the Shift latch (a tap, turns while latched, a long hold, Shift + turn, leaving the page) and what the
 * screen says.
 *   SDK=<hundekraft-source>/ext/kennel/synth_sdk
 *   cc -std=gnu99 -DOP1_HOST -I mock -I ../woof -I $SDK fx_test.c harness.c ../woof/woof.c ../woof/wf_dsp.c ../woof/wf_screen.c -lm -o fx_test && ./fx_test */
#include <string.h>
#include <math.h>
#include "groove.h"
#include "op1_plugin.h"
#include "wf_fx.h"
extern const op1_screen_t SCREEN_woof;
extern uint8_t host_shift_held;
extern int16_t host_words[3][8];
extern int host_fx_pos;
extern FILE *host_out;

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void words(int pos, int model, double drive, double tone, double mix, int lowcut, int highcut, int comp, int level, int fat)
{
    int16_t *w = host_words[pos];
    w[0] = wf_step_word(model, WF_MODELS); w[1] = (int16_t)(drive * 32767); w[2] = (int16_t)(tone * 32767); w[3] = (int16_t)(mix * 32767);
    w[4] = 0; w[5] = wf_step_word(lowcut, WF_LOWCUTS); w[6] = wf_step_word(highcut, WF_HIGHCUTS);
    w[7] = (int16_t)(comp | fat << 7 | level << 8);
}
static int16_t dry[NS], out[NS], outr[NS];
static int frame_every = 16;                            /* blocks a screen frame (~43 fps) */
static void frame(void) { SCREEN_woof.update(0, 16); }
static void run(int pos, int n0, int n, int16_t *l, int16_t *r, int frames)   /* blocks n0 .. n0 + n of the groove */
{
    for (int b = n0; b < n0 + n; b++) {
        int16_t *bl = l + b * 64;
        memcpy(bl, dry + b * 64, 128);
        if (r) { memset(r + b * 64, 0, 128); FX_woof.render_stereo(pos, bl, r + b * 64, host_words[pos]); }
        else FX_woof.mono.render(pos, bl, host_words[pos]);
        if (frames && b % frame_every == 0) frame();
    }
}
static double loud(const int16_t *x, int b0, int b1) { return kweight_db(x, b0 * 64, b1 * 64); }
static double band_db(const int16_t *x, int b0, int b1, double hz, int high)   /* energy under (or over) hz, two poles */
{
    double a = 0, c = 0, e = 0; const double k = 1 - exp(-2 * M_PI * hz / SR);
    for (int i = b0 * 64; i < b1 * 64; i++) {
        a += (x[i] - a) * k; const double h1 = x[i] - a;              /* low: a then c; high: h1 then h2 */
        c += ((high ? h1 : a) - c) * k; const double v = high ? h1 - c : c; e += v * v;
    }
    return 10 * log10(e / ((b1 - b0) * 64) + 1e-9);
}

/* the screen's texts, as one string */
static char texts[8192];
static void screen_texts(void)
{
    char *buf = 0; size_t len = 0;
    host_out = open_memstream(&buf, &len);
    frame();
    fclose(host_out); host_out = 0;
    texts[0] = 0;
    for (char *p = buf; p && *p; ) {
        char *e = strchr(p, '\n'); if (!e) break; *e = 0;
        if (!strncmp(p, "TEXT", 4)) { const char *s = p; for (int k = 0; k < 8 && s; k++) s = strchr(s + 1, ' '); if (s) { strcat(texts, s + 1); strcat(texts, "|"); } }
        p = e + 1;
    }
    free(buf);
}

int main(void)
{
    groove(dry);
    const int NB = NS / 64;
    host_fx_pos = 0;
    SCREEN_woof.init(0);
    static const char *const nm[WF_MODELS] = { "RUFF", "GROWL", "BARK", "SNARL", "HOWL", "WHINE", "BITE" };

    /* every model at 70 %: as loud as the dry groove (within 2 dB; RUFF is louder by design), nothing pinned at full
     * scale, no DC */
    for (int m = 0; m < WF_MODELS; m++) {
        FX_woof.mono.init(0); words(0, m, .7, .5, 1, 0, WF_HC_OFF, 0, 24, 0);
        run(0, 0, NB, out, 0, 0);
        const double d = loud(out, 690, NB) - loud(dry, 690, NB);
        int pinned = 0; double dc = 0;
        for (int i = 690 * 64; i < NS; i++) { pinned += out[i] == 32767 || out[i] == -32767; dc += out[i]; }
        dc /= NS - 690 * 64;
        CHECK(m == 0 ? d > 0.5 && d < 5 : d > -2 && d < 2, "%s loudness %+.1f dB", nm[m], d);
        CHECK(pinned < 20, "%s: %d samples at full scale", nm[m], pinned);
        CHECK(dc > -200 && dc < 200, "%s: DC %.0f", nm[m], dc);
        printf("%-6s at 70 %%: %+.1f dB against dry, %d at full scale, DC %.0f\n", nm[m], d, pinned, dc);
    }

    /* the master: its left side is the same chain as a mono position's, its right side its own (silence stays silent) */
    FX_woof.mono.init(0); words(0, 4, .6, .5, 1, 0, WF_HC_OFF, 0, 24, 0); run(0, 0, 400, out, 0, 0);
    FX_woof.mono.init(2); words(2, 4, .6, .5, 1, 0, WF_HC_OFF, 0, 24, 0); static int16_t ml[NS]; run(2, 0, 400, ml, outr, 0);
    { int same = 1, quiet = 1; for (int i = 0; i < 400 * 64; i++) { same &= ml[i] == out[i]; quiet &= outr[i] > -40 && outr[i] < 40; }
      CHECK(same, "master left differs from mono"); CHECK(quiet, "master right not silent with a silent input"); }

    /* BYPASS (orange's latch flag): 12 ms later the output is the input, sample for sample; and back. Green's flag does nothing */
    FX_woof.mono.init(0); words(0, 3, .9, .5, 1, 0, WF_HC_OFF, 0, 24, 0); op1_fx_page[0][1] = 1; run(0, 0, 200, out, 0, 0); op1_fx_page[0][1] = 0;
    { int diff = 0; for (int i = 100 * 64; i < 200 * 64; i++) diff += out[i] != dry[i]; CHECK(diff > 1000, "green's flag bypassed"); }
    FX_woof.mono.init(0); words(0, 3, .9, .5, 1, 0, WF_HC_OFF, 0, 24, 0); run(0, 0, 200, out, 0, 0);
    op1_fx_page[0][3] = 1; run(0, 200, 100, out, 0, 0);
    { int same = 1; for (int i = 220 * 64; i < 300 * 64; i++) same &= out[i] == dry[i]; CHECK(same, "BYPASS isn't the untouched input"); }
    op1_fx_page[0][3] = 0; run(0, 300, 100, out, 0, 0);
    { int diff = 0; for (int i = 320 * 64; i < 400 * 64; i++) diff += out[i] != dry[i]; CHECK(diff > 1000, "back from BYPASS: still untouched"); }

    /* word 7 bit 7 (0.1 .. 0.3's FAT) changes nothing now */
    {   static int16_t a[NS];
        FX_woof.mono.init(0); words(0, 1, .4, .5, 1, 0, WF_HC_OFF, 0, 24, 0); run(0, 0, 300, a, 0, 0);
        FX_woof.mono.init(0); words(0, 1, .4, .5, 1, 0, WF_HC_OFF, 0, 24, 1); run(0, 0, 300, out, 0, 0);
        CHECK(!memcmp(a, out, 300 * 128), "word 7 bit 7 still changes the sound"); }

    /* the Shift values: LEVEL +12 dB is 4x, -24 dB a 16th; LOW CUT 600 Hz takes the lows; HIGH CUT 1k the highs */
    {   double l0, lp, lm;
        FX_woof.mono.init(0); words(0, 2, .3, .5, 1, 0, WF_HC_OFF, 0, 24, 0); run(0, 0, 690, out, 0, 0); l0 = loud(out, 200, 690);
        FX_woof.mono.init(0); words(0, 2, .3, .5, 1, 0, WF_HC_OFF, 0, 36, 0); run(0, 0, 690, out, 0, 0); lp = loud(out, 200, 690);
        FX_woof.mono.init(0); words(0, 2, .3, .5, 1, 0, WF_HC_OFF, 0, 0, 0); run(0, 0, 690, out, 0, 0); lm = loud(out, 200, 690);
        CHECK(lp - l0 > 8 && lm - l0 < -22, "LEVEL: +12 gives %+.1f, -24 gives %+.1f", lp - l0, lm - l0);
        printf("LEVEL: +12 dB gives %+.1f, -24 dB gives %+.1f (+12 clips some: the groove peaks at -4 dBFS)\n", lp - l0, lm - l0); }

    /* LOW CUT and HIGH CUT come after the drive (0.5; LOW CUT was into it till 0.4, and the drive grew the lows back):
     * on every model at DRIVE 50 %, LOW CUT 600 Hz takes 18 dB off under 120 Hz (0.4: 5 .. 14), HIGH CUT 1k 10 dB off over
     * 4 kHz (12 .. 25: the darker models have less up there to take) */
    for (int m = 0; m < WF_MODELS; m++) {
        double lo0, hi0, lo, hi;
        FX_woof.mono.init(0); words(0, m, .5, .5, 1, 0, WF_HC_OFF, 0, 24, 0); run(0, 0, 690, out, 0, 0);
        lo0 = band_db(out, 200, 690, 120, 0); hi0 = band_db(out, 200, 690, 4000, 1);
        FX_woof.mono.init(0); words(0, m, .5, .5, 1, WF_LOWCUTS - 1, WF_HC_OFF, 0, 24, 0); run(0, 0, 690, out, 0, 0); lo = band_db(out, 200, 690, 120, 0);
        FX_woof.mono.init(0); words(0, m, .5, .5, 1, 0, 0, 0, 24, 0); run(0, 0, 690, out, 0, 0); hi = band_db(out, 200, 690, 4000, 1);
        CHECK(lo - lo0 < -18 && hi - hi0 < -10, "model %d: LOW CUT 600 takes %+.1f dB under 120 Hz, HIGH CUT 1k %+.1f over 4k", m, lo - lo0, hi - hi0);
        if (m == 0 || m == WF_M_BITE) printf("model %d: LOW CUT 600 Hz %+.1f dB under 120 Hz, HIGH CUT 1k %+.1f dB over 4 kHz\n", m, lo - lo0, hi - hi0);
    }

    /* the Shift latch. Frames every 16 blocks (23 ms); a tap is Shift down and up within 250 ms */
    FX_woof.mono.init(0); words(0, 0, .5, .5, 1, 0, WF_HC_OFF, 0, 24, 0);
    int b = 0;
#define FRAMES(n) do { run(0, b, (n) * frame_every, out, 0, 1); b += (n) * frame_every; } while (0)
    FRAMES(4);
    host_shift_held = 1; FRAMES(4); host_shift_held = 0; FRAMES(2);        /* ~90 ms */
    CHECK(wf_st.latch, "a quick tap didn't latch");
    screen_texts(); CHECK(strstr(texts, "low cut") && strstr(texts, "high cut"), "latched: no Shift row (%s)", texts);
    {   const int16_t d0 = host_words[0][1], w6 = host_words[0][6];
        host_words[0][1] = (int16_t)(d0 + 2000); FRAMES(1);                 /* the core turns DRIVE up ~6 %: HIGH CUT is OFF, */
        CHECK(host_words[0][1] == d0 && wf_step(host_words[0][6], WF_HIGHCUTS) == WF_HC_OFF,   /* its top: it stays */
              "latched: DRIVE up: DRIVE %d, HIGH CUT %d", host_words[0][1], wf_step(host_words[0][6], WF_HIGHCUTS));
        host_words[0][1] = (int16_t)(d0 - 2000); FRAMES(1);                 /* down ~6 %: the highs roll back six steps, to 5k */
        CHECK(host_words[0][1] == d0, "latched: DRIVE wasn't put back");
        CHECK(wf_step(host_words[0][6], WF_HIGHCUTS) == wf_step(w6, WF_HIGHCUTS) - 6, "latched: HIGH CUT went %d -> %d",
              wf_step(w6, WF_HIGHCUTS), wf_step(host_words[0][6], WF_HIGHCUTS));
        screen_texts(); CHECK(strstr(texts, "|5k|"), "latched: HIGH CUT 6 steps back from OFF isn't 5k (%s)", texts);
        host_words[0][0] = wf_step_word(1, WF_MODELS); FRAMES(1);           /* MODEL a step on: LOW CUT a step */
        CHECK(wf_step(host_words[0][0], WF_MODELS) == 0 && wf_step(host_words[0][5], WF_LOWCUTS) == 1, "latched: MODEL -> LOW CUT");
        host_words[0][0] = wf_step_word(6, WF_MODELS); FRAMES(1);           /* a step back (round the end): LOW CUT back */
        CHECK(wf_step(host_words[0][0], WF_MODELS) == 0 && wf_step(host_words[0][5], WF_LOWCUTS) == 0, "latched: MODEL back -> LOW CUT back");
        host_words[0][3] = (int16_t)(host_words[0][3] - 300); FRAMES(1);   /* MIX a detent down: LEVEL -1 */
        CHECK(wf_level_of(host_words[0][7]) == 23, "latched: MIX -> LEVEL %d", wf_level_of(host_words[0][7]));
        host_words[0][2] = (int16_t)(host_words[0][2] + 3300); FRAMES(1);  /* TONE up 10 %: COMP +10 */
        CHECK(wf_comp_of(host_words[0][7]) == 10, "latched: TONE -> COMP %d", wf_comp_of(host_words[0][7]));
        screen_texts(); CHECK(strstr(texts, "10%") && strstr(texts, "-1 db"), "latched values (%s)", texts); }
    host_shift_held = 1; FRAMES(3); host_shift_held = 0; FRAMES(2);
    CHECK(!wf_st.latch, "a second tap didn't let go");
    screen_texts(); CHECK(strstr(texts, "model") && strstr(texts, "ruff"), "unlatched: no page-1 row (%s)", texts);
    host_shift_held = 1; FRAMES(14); host_shift_held = 0; FRAMES(2);       /* 330 ms: a hold */
    CHECK(!wf_st.latch, "a long hold latched");
    host_shift_held = 1; FRAMES(2); host_words[0][6] = wf_step_word(3, WF_HIGHCUTS); FRAMES(2); host_shift_held = 0; FRAMES(2);
    CHECK(!wf_st.latch, "Shift + turn latched");
    host_shift_held = 1; FRAMES(3); host_shift_held = 0; FRAMES(2);
    CHECK(wf_st.latch, "latch again");
    run(0, b, 400, out, 0, 0); b += 400;                                   /* 0.6 s without a frame: the page was left */
    CHECK(!wf_st.latch, "leaving the page didn't let go of the latch");

    /* the screen's words: MODEL / DRIVE / TONE / MIX; WHINE's TONE in Hz; BITE's white is OP; Shift held: the Shift row;
     * BYPASS bright while on */
    words(0, 0, .64, .5, 1, 5, 9, 40, 24, 0); FRAMES(2); screen_texts();
    CHECK(strstr(texts, "ruff|") && strstr(texts, "64%|") && strstr(texts, "100%|"), "page 1 (%s)", texts);
    words(0, 5, .8, .5, 1, 0, WF_HC_OFF, 0, 24, 0); FRAMES(2); screen_texts();
    CHECK(strstr(texts, "whine|") && strstr(texts, "tone|50%|"), "WHINE (%s)", texts);   /* a percentage, as the others (0.4) */
    words(0, 6, .9, .57, 1, 0, WF_HC_OFF, 0, 24, 0); FRAMES(2); screen_texts();
    CHECK(strstr(texts, "op|") && strstr(texts, "xor 71%|"), "BITE (%s)", texts);
    words(0, 2, .5, .5, 1, 5, 9, 40, 30, 1); host_shift_held = 1; FRAMES(12); screen_texts(); host_shift_held = 0;   /* held, not a tap */
    CHECK(strstr(texts, "80 hz|") && strstr(texts, "12k|") && strstr(texts, "40%|") && strstr(texts, "+6 db|"), "Shift row (%s)", texts);
    op1_fx_page[0][3] = 1; FRAMES(30); screen_texts(); op1_fx_page[0][3] = 0;
    CHECK(!strstr(texts, "fat|") && strstr(texts, "bypass|"), "header (%s)", texts);
    printf("screen, bypassed: %s\n", texts);

    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
