/* the rest (0.20, woof.c): the FX with it against the FX without (-DWF_NO_REST), sample for sample, on a track and the
 * master, every model, through sound, long silences, a DC offset, turns, pushes and model changes in the silence, and
 * prints a hash per run and how many blocks were skipped. Exact when the hashes of the two builds match line for line.
 *   cc -std=gnu99 -O2 -DOP1_HOST -I . -I mock -I ../woof -I $SDK rest_test.c harness.c ../woof/woof.c ../woof/wf_dsp.c ../woof/wf_screen.c -lm -o rest_test [-DWF_NO_REST] */
#include <string.h>
#include "groove.h"
#include "op1_plugin.h"
#include "wf_fx.h"
extern int16_t host_words[3][8];
extern uint32_t host_rest_skips;
static int16_t g[NS];
static uint32_t h;
static void hash(const int16_t *b) { for (int i = 0; i < 64; i++) h = (h ^ (uint16_t)b[i]) * 0x01000193u; }
static void words(int pos, int m, double d, double t, double x, int lc, int hc, int comp, int lev)
{
    int16_t *w = host_words[pos];
    w[0] = wf_step_word(m, WF_MODELS); w[1] = (int16_t)(d * 32767); w[2] = (int16_t)(t * 32767); w[3] = (int16_t)(x * 32767);
    w[5] = wf_step_word(lc, WF_LOWCUTS); w[6] = wf_step_word(hc, WF_HIGHCUTS); w[7] = (int16_t)(comp | lev << 8);
}
static int gb;
static void run(int pos, int n, int kind)                /* kind 0 the groove, 1 silence, 2 DC -1 / +3, 3 a click then silence */
{
    for (int k = 0; k < n; k++) {
        int16_t l[64], r[64];
        if (kind == 0) { memcpy(l, g + gb * 64, 128); memcpy(r, g + ((gb + 7) % (NS / 64 - 8)) * 64, 128); gb = (gb + 1) % (NS / 64 - 8); }
        else for (int i = 0; i < 64; i++) { l[i] = kind == 2 ? -1 : 0; r[i] = kind == 2 ? 3 : 0; }
        if (kind == 3 && k == 0) { l[5] = 20000; r[9] = -15000; }
        if (pos == 2) { FX_woof.render_stereo(pos, l, r, host_words[pos]); hash(l); hash(r); }
        else { FX_woof.mono.render(pos, l, host_words[pos]); hash(l); }
    }
}
int main(void)
{
    groove(g);
    for (int pos = 0; pos <= 2; pos += 2)
        for (int m = 0; m < WF_MODELS; m++) {
            h = 0x811C9DC5u; host_rest_skips = 0; gb = 0;
            FX_woof.mono.init(pos);
            words(pos, m, .7, .5, 1, 0, WF_HC_OFF, 0, 24);
            run(pos, 200, 1);                          /* silence from the start */
            run(pos, 300, 0); run(pos, 4000, 1);       /* a tail into silence */
            words(pos, m, .9, .3, .8, 4, 7, 50, 30); run(pos, 1500, 1);   /* a turn in the silence */
            op1_fx_page[pos][3] = 1; run(pos, 800, 1); op1_fx_page[pos][3] = 0; run(pos, 800, 1);   /* BYPASS on, off */
            run(pos, 3000, 2);                         /* a DC offset */
            run(pos, 1, 3); run(pos, 3000, 1);         /* a click, then silence */
            words(pos, (m + 3) % WF_MODELS, .5, .5, 1, 0, WF_HC_OFF, 0, 24); run(pos, 2000, 1);   /* a model change */
            words(pos, m, .7, .5, 1, 0, WF_HC_OFF, 0, 24); run(pos, 300, 0); run(pos, 3000, 1);
            printf("%s model %d: %08x  skipped %5u of 20901\n", pos ? "master" : "track ", m, h, host_rest_skips);
        }
    return 0;
}
