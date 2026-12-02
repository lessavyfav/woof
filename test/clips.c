/* WOOF's demo clips: the groove (groove.h) run through wf_render in 64-sample blocks as the OP-1 calls it, with DRIVE
 * sweeping 0 -> 100 % over 12 s, one WAV per model; and two TONE sweeps (BITE's operators at 85 % DRIVE, WHINE's modes at
 * 75 %). Prints each clip's RMS against the dry groove's, by second.
 *   cc -O2 -I../woof clips.c ../woof/wf_dsp.c -lm -o clips && ./clips <out dir> [model names...] */
#include <string.h>
#include "groove.h"
#include "wf_dsp.h"

static const char *names[] = { "ruff", "growl", "bark", "snarl", "howl", "whine", "bite" };   /* TAPE, TUBE, AMP, DIST, FUZZ, WHINE, BITE */

static void run(const char *dir, const char *name, int m, int sweep_tone, int fixed, const int16_t *dry, int16_t *buf)
{
    wf_state st; wf_init(&st);
    memcpy(buf, dry, NS * sizeof *buf);
    for (int b = 0; b + 64 <= NS; b += 64) {
        const int ramp = (int)(32767.0 * b / NS);
        wf_params p = { m, sweep_tone ? fixed : ramp, sweep_tone ? ramp : fixed, 32767, 0, WF_HC_OFF, 0, WF_OUT_0DB, 0, 0 };
        wf_render(&st, &p, buf + b);
    }
    char path[512]; snprintf(path, sizeof path, "%s/woof-%s.wav", dir, name); wav(path, buf, NS);
    printf("%-12s loudness vs dry (dB, K-weighted, by 2 s):", name);
    for (int sec = 0; sec < SECS; sec += 2) printf(" %+.1f", kweight_db(buf, sec * SR, (sec + 2) * SR) - kweight_db(dry, sec * SR, (sec + 2) * SR));
    int clipped = 0; double dc = 0; for (int i = 0; i < NS; i++) { clipped += buf[i] == 32767 || buf[i] == -32767; dc += buf[i]; }
    printf("  (%d at full scale, DC %.0f)\n", clipped, dc / NS);
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : ".";
    static int16_t dry[NS], buf[NS];
    groove(dry);
    char path[512]; snprintf(path, sizeof path, "%s/woof-0-dry.wav", dir); wav(path, dry, NS);
    for (int m = 0; m < WF_MODELS; m++) {
        int want = argc <= 2; for (int k = 2; k < argc; k++) want |= !strcmp(argv[k], names[m]);
        char label[32]; snprintf(label, sizeof label, "%d-%s", m + 1, names[m]);   /* numbered in the MODEL knob's order */
        if (want) run(dir, label, m, 0, m == WF_M_BITE ? 20644 : 16384, dry, buf);   /* BITE: TONE at 63 %, XOR at 90 % */
    }
    int want = argc <= 2; for (int k = 2; k < argc; k++) want |= !strcmp(argv[k], "ops");
    if (want) { run(dir, "6-whine-tone", WF_M_WHINE, 1, 24575, dry, buf); run(dir, "7-bite-ops", WF_M_BITE, 1, 27852, dry, buf); }
    for (int k = 2; k < argc; k++) if (!strcmp(argv[k], "whine100")) run(dir, "6-whine-tone-100", WF_M_WHINE, 1, 32767, dry, buf);
    return 0;
}
