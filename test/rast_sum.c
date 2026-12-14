/* the screen's pixels for speed work (0.17): scenes run on the demo groove, a frame every 16 blocks, each frame drawn
 * into the harness's stand-in rasterizer (cleared first, as R246 clears the raster) and hashed; prints a hash per
 * scene and the drawing calls a frame (mean, max). Build it against the old sources and the new: a drawing change is
 * exact when every hash matches.
 *   cc -std=gnu99 -O2 -DOP1_HOST -I mock -I ../woof -I $SDK rast_sum.c harness.c ../woof/woof.c ../woof/wf_dsp.c ../woof/wf_screen.c -lm -o rast_sum */
#include <string.h>
#include "groove.h"
#include "op1_plugin.h"
#include "wf_fx.h"
extern const op1_screen_t SCREEN_woof;
extern int16_t host_words[3][8];
extern int host_fx_pos, host_pix_on;
extern uint8_t host_shift_held;
extern uint16_t host_pix[400 * 200];
extern long host_nlines, host_ntexts;
static int16_t g[NS];
static void words(int pos, int model, double drive, double tone, double mix, int lc, int hc, int comp, int level)
{
    int16_t *w = host_words[pos];
    w[0] = wf_step_word(model, WF_MODELS); w[1] = (int16_t)(drive * 32767); w[2] = (int16_t)(tone * 32767); w[3] = (int16_t)(mix * 32767);
    w[4] = 0; w[5] = wf_step_word(lc, WF_LOWCUTS); w[6] = wf_step_word(hc, WF_HIGHCUTS); w[7] = (int16_t)(comp | level << 8);
}
int main(void)
{
    groove(g); host_pix_on = 1;
    static const char *const name[] = { "ruff", "growl", "bark", "snarl", "howl", "whine", "bite", "drive sweep", "tone sweep",
                                        "shift held", "latched", "bypass", "off", "master", "quiet" };
    int b = 0;
    for (int sc = 0; sc < 15; sc++) {
        const int pos = sc == 13 ? 2 : 0;
        host_fx_pos = pos; FX_woof.mono.init(pos); SCREEN_woof.init(0);
        op1_fx_page[pos][3] = sc == 11; host_shift_held = 0;
        uint32_t h = 0x811C9DC5u; long calls = 0, mx = 0;
        const int frames = 150;
        for (int f = 0; f < frames; f++) {
            const double u = f / (double)(frames - 1);
            if (sc < 7) words(pos, sc, .15 + .8 * ((f / 30) % 4) / 3.0, .5, 1, 0, WF_HC_OFF, 0, 24);
            else if (sc == 7) words(pos, 3, u, .5, 1, 0, WF_HC_OFF, 0, 24);      /* every hand-over */
            else if (sc == 8) words(pos, 6, .9, u, 1, 0, WF_HC_OFF, 0, 24);      /* BITE's operators */
            else if (sc == 9) { words(pos, 1, .55, .5, 1, f / 14, 11 - f / 14, f % 101, 24); host_shift_held = f > 5; }
            else if (sc == 10) { words(pos, 1, .55, .5, 1, 5, 9, 40, 24); host_shift_held = f == 3 || f == 4; }
            else if (sc == 13) words(pos, f / 22 % 7, .3 + .6 * u, .5, .8, 3, 8, 30, 26);
            else words(pos, 0, .64, .5, 1, 0, WF_HC_OFF, 0, 24);
            const int run = sc == 12 ? f < 40 : 1;                          /* off: the blocks stop */
            for (int k = 0; k < 16 && run; k++, b = (b + 1) % (NS / 64)) {
                int16_t l[64], r[64];
                memcpy(l, g + b * 64, 128);
                if (sc == 14) for (int i = 0; i < 64; i++) l[i] = (int16_t)(l[i] >> 7);   /* nearly silent */
                if (pos == 2) { memcpy(r, l, 128); FX_woof.render_stereo(pos, l, r, host_words[pos]); }
                else FX_woof.mono.render(pos, l, host_words[pos]);
            }
            memset(host_pix, 0, sizeof host_pix);
            const long n0 = host_nlines + host_ntexts;
            SCREEN_woof.update(0, 33);
            const long n = host_nlines + host_ntexts - n0;
            calls += n; if (n > mx) mx = n;
            for (int i = 0; i < 400 * 200; i++) h = (h ^ host_pix[i]) * 0x01000193u;
        }
        printf("%-12s %08x  calls a frame: mean %4ld max %4ld\n", name[sc], h, calls / frames, mx);
    }
    return 0;
}
