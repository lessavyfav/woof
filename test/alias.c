/* aliasing check: a sine through a model at full drive; the share of energy away from the sine's harmonics (aliases,
 * folded back below 22 kHz), in dB. Build with and without -DWF_NO_ADAA to compare.
 *   cc -O2 -I../woof alias.c ../woof/wf_dsp.c -lm -o alias && ./alias <model 0..6> <hz> */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "wf_dsp.h"
#define N 16384
int main(int argc, char **argv)
{
    const int m = argc > 1 ? atoi(argv[1]) : 4; const double hz = argc > 2 ? atof(argv[2]) : 3500;
    static int16_t b[N + 8192]; wf_state st; wf_init(&st);
    for (int i = 0; i < N + 8192; i++) b[i] = (int16_t)lrint(16000 * sin(2 * M_PI * hz * i / 44100.0));
    for (int k = 0; k + 64 <= N + 8192; k += 64) { wf_params p = { m, 32767, 16384, 32767, 0, WF_HC_OFF, 0, WF_OUT_0DB, 0, 0 }; wf_render(&st, &p, b + k); }
    const int16_t *y = b + 8192; double harm = 0, alias = 0;
    for (int k = 1; k < N / 2; k++) {                     /* a Hann-windowed DFT */
        double re = 0, im = 0;
        for (int n = 0; n < N; n++) { const double w = 0.5 - 0.5 * cos(2 * M_PI * n / N); re += w * y[n] * cos(2 * M_PI * k * n / N); im -= w * y[n] * sin(2 * M_PI * k * n / N); }
        const double e = re * re + im * im, f = k * 44100.0 / N, h = f / hz, d = fabs(h - round(h)) * hz;
        if (d < 3 * 44100.0 / N) harm += e; else alias += e;
    }
    printf("model %d at %.0f Hz: aliases %.1f dB below the harmonics\n", m, hz, 10 * log10(harm / alias));
    return 0;
}
