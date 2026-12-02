/* writes one WOOF frame as a list of lines and texts (woof_render.py draws it in the OP-1's font): the plugin's own
 * effect and screen code on the host mock, fed the demo groove. argv[1] = the scene, argv[2] an animation's frame.
 *   cc -std=gnu99 -DOP1_HOST -I mock -I ../woof -I $SDK preview.c harness.c ../woof/woof.c ../woof/wf_dsp.c ../woof/wf_screen.c -lm -o preview */
#include <string.h>
#include <stdlib.h>
#include "groove.h"
#include "op1_plugin.h"
#include "wf_fx.h"
extern const op1_screen_t SCREEN_woof;
extern uint8_t host_shift_held;
extern int16_t host_words[3][8];
extern int host_fx_pos;
extern FILE *host_out;
static void words(int model, double drive, double tone, double mix, int lowcut, int highcut, int comp, int level, int fat)
{
    int16_t *w = host_words[0];
    w[0] = wf_step_word(model, WF_MODELS); w[1] = (int16_t)(drive * 32767); w[2] = (int16_t)(tone * 32767); w[3] = (int16_t)(mix * 32767);
    w[5] = wf_step_word(lowcut, WF_LOWCUTS); w[6] = wf_step_word(highcut, WF_HIGHCUTS); w[7] = (int16_t)(comp | fat << 7 | level << 8);
}
int main(int argc, char **argv)
{
    const char *sc = argc > 1 ? argv[1] : "ruff";
    const int fi = argc > 2 ? atoi(argv[2]) : 0;       /* an animation's frame (opfont_render: "scene:frame") */
    static int16_t g[NS]; groove(g);
    host_fx_pos = 0;
    FX_woof.mono.init(0);
    SCREEN_woof.init(0);
    int shift = 0, off = 0, latch = 0, at = 300;      /* at: the block the frame is drawn after (300: ~0.4 s in) */
    if (!strcmp(sc, "default")) words(0, .5, .5, 1, 0, WF_HC_OFF, 0, 24, 0);    /* as it loads */
    else if (!strcmp(sc, "ruff")) words(0, .64, .5, 1, 0, WF_HC_OFF, 0, 24, 0);
    else if (!strcmp(sc, "growl")) words(1, .55, .5, 1, 0, WF_HC_OFF, 0, 24, 0);
    else if (!strcmp(sc, "bark")) words(2, .6, .5, 1, 0, WF_HC_OFF, 0, 24, 0);
    else if (!strcmp(sc, "snarl")) words(3, .7, .5, 1, 0, WF_HC_OFF, 0, 24, 0);
    else if (!strcmp(sc, "howl")) words(4, .7, .5, 1, 0, WF_HC_OFF, 0, 24, 0);
    else if (!strcmp(sc, "whine")) { words(5, .8, .5, 1, 0, WF_HC_OFF, 0, 24, 0); at = 520; }
    else if (!strcmp(sc, "bite")) { words(6, .9, .57, 1, 0, WF_HC_OFF, 0, 24, 0); at = 560; }
    else if (!strcmp(sc, "shift")) { words(1, .55, .5, 1, 5, 9, 40, 24, 1); shift = 1; }
    else if (!strcmp(sc, "shift-default")) { words(0, .5, .5, 1, 0, WF_HC_OFF, 0, 24, 0); shift = 1; }   /* as it loads */
    else if (!strcmp(sc, "latched")) { words(1, .55, .5, 1, 5, 9, 40, 24, 1); latch = 1; }
    else if (!strcmp(sc, "bypass")) { words(3, .7, .5, 1, 0, WF_HC_OFF, 0, 24, 0); op1_fx_page[0][3] = 1; }
    else if (!strcmp(sc, "off")) { words(0, .64, .5, 1, 0, WF_HC_OFF, 0, 24, 0); off = 1; }
    /* the README's GIFs: "models", MODEL turned through the seven (12 frames each, at each one's still's DRIVE and TONE);
     * "drive", SNARL with DRIVE 0 -> 100 % (60 frames); the groove runs on 24 blocks (35 ms) a frame */
    else if (!strcmp(sc, "models")) {
        static const double dr[WF_MODELS] = { .25, .3, .55, .7, .74, .86, .92 }, tn[WF_MODELS] = { .5, .5, .5, .5, .5, .5, .57 };   /* 0.11: DRIVEs spread so Pippi shows all three moods */
        const int m = (fi / 12) % WF_MODELS; words(m, dr[m], tn[m], 1, 0, WF_HC_OFF, 0, 24, 0); at = 600 + fi * 24; }
    else if (!strcmp(sc, "drive")) { words(3, fi / 59.0, .5, 1, 0, WF_HC_OFF, 0, 24, 0); at = 600 + fi * 24; }
    /* the README banner's montage (readme_banner_montage.py): "cuts", Shift held on BARK, LOW CUT turned up OFF -> 100 Hz
     * (frames 0..35), then HIGH CUT down OFF -> 5k (36..71); "bypassing", HOWL with BYPASS pushed on and off every 18 frames */
    else if (!strcmp(sc, "cuts")) {
        const int lc = fi < 36 ? fi / 6 : 6, hc = fi < 36 ? WF_HC_OFF : WF_HC_OFF - 1 - (fi - 36) / 6;
        words(2, .6, .5, 1, lc, hc, 0, 24, 0); shift = 1; at = 600 + fi * 24; }
    else if (!strcmp(sc, "bypassing")) { words(4, .74, .5, 1, 0, WF_HC_OFF, 0, 24, 0); op1_fx_page[0][3] = (fi / 18) & 1; at = 600 + fi * 24; }
    for (int b = 0; b < at; b++) {
        int16_t buf[64]; memcpy(buf, g + b * 64, sizeof buf);
        FX_woof.mono.render(0, buf, host_words[0]);
        if (b % 16 == 0) {
            if (latch && b == 64) host_shift_held = 1;                 /* a tap at ~0.1 s */
            if (latch && b == 112) host_shift_held = 0;
            if (shift && b > at - 200) host_shift_held = 1;            /* held */
            SCREEN_woof.update(0, 16);
        }
    }
    if (off) for (int f = 0; f < 5; f++) SCREEN_woof.update(0, 16);   /* no blocks: the effect is off */
    host_out = stdout;
    printf("FRAME\n");
    SCREEN_woof.update(0, 16);
    return 0;
}
