/* the sound's checksum for speed work (0.17): every model through the FX (woof.c, as the OP-1 calls it) over a sweep of
 * DRIVE, TONE, MIX, the cuts, COMP and LEVEL, on a track (mono) and on the master (stereo, both sides), the demo
 * groove as input; prints one FNV hash per model and path. Build it against the old sources and the new: a speed
 * change is exact when every line matches.
 *   cc -std=gnu99 -O2 -DOP1_HOST -I mock -I ../woof -I $SDK speed_sum.c harness.c ../woof/woof.c ../woof/wf_dsp.c ../woof/wf_screen.c -lm -o speed_sum */
#include <string.h>
#include "groove.h"
#include "op1_plugin.h"
#include "wf_fx.h"
extern int16_t host_words[3][8];
static int16_t g[NS];
static uint32_t h;
static void hash(const int16_t *b) { for (int i = 0; i < 64; i++) h = (h ^ (uint16_t)b[i]) * 0x01000193u; }
int main(void)
{
    groove(g);
    static const double dr[] = { 0, .2, .45, .7, .9, 1 }, tn[] = { 0, .5, 1 }, mx[] = { .5, 1 };
    static const int cuts[][4] = { { 0, WF_HC_OFF, 0, 24 }, { 6, 5, 60, 30 }, { 11, 0, 100, 0 } };   /* lowcut, highcut, comp, level */
    for (int pos = 0; pos <= 2; pos += 2)
        for (int m = 0; m < WF_MODELS; m++) {
            h = 0x811C9DC5u;
            FX_woof.mono.init(pos);
            int b = 0;
            for (unsigned a = 0; a < sizeof dr / sizeof *dr; a++) for (unsigned t = 0; t < 3; t++) for (unsigned x = 0; x < 2; x++) for (unsigned c = 0; c < 3; c++) {
                int16_t *w = host_words[pos];
                w[0] = wf_step_word(m, WF_MODELS); w[1] = (int16_t)(dr[a] * 32767); w[2] = (int16_t)(tn[t] * 32767); w[3] = (int16_t)(mx[x] * 32767);
                w[4] = 0; w[5] = wf_step_word(cuts[c][0], WF_LOWCUTS); w[6] = wf_step_word(cuts[c][1], WF_HIGHCUTS); w[7] = (int16_t)(cuts[c][2] | cuts[c][3] << 8);
                op1_fx_page[pos][3] = (a + t + x + c) % 9 == 4;            /* BYPASS now and then */
                for (int k = 0; k < 24; k++, b = (b + 1) % (NS / 64 - 8)) {
                    int16_t l[64], r[64];
                    memcpy(l, g + b * 64, 128);
                    if (pos == 2) { memcpy(r, g + (b + 7) * 64, 128); FX_woof.render_stereo(pos, l, r, w); hash(l); hash(r); }
                    else { FX_woof.mono.render(pos, l, w); hash(l); }
                }
            }
            op1_fx_page[pos][3] = 0;
            printf("%s model %d: %08x\n", pos ? "master" : "track ", m, h);
        }
    return 0;
}
