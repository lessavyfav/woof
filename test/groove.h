/* the demo groove (saw bass, a minor pad, kick / snare / hats) at 120 bpm, and a WAV writer: test/clips.c and calib.c */
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#define SR 44100
#define SECS 12
#define NS (SR * SECS)

__attribute__((unused)) static void wav(const char *path, const int16_t *s, int n)
{
    FILE *f = fopen(path, "wb"); if (!f) { perror(path); exit(1); }
    uint32_t sz = (uint32_t)n * 2;
    fwrite("RIFF", 1, 4, f); uint32_t v = 36 + sz; fwrite(&v, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    v = 16; fwrite(&v, 4, 1, f); uint16_t h = 1; fwrite(&h, 2, 1, f); h = 1; fwrite(&h, 2, 1, f);
    v = SR; fwrite(&v, 4, 1, f); v = SR * 2; fwrite(&v, 4, 1, f); h = 2; fwrite(&h, 2, 1, f); h = 16; fwrite(&h, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&sz, 4, 1, f); fwrite(s, 2, (size_t)n, f); fclose(f);
}

static double hz(int midi) { return 440.0 * pow(2.0, (midi - 69) / 12.0); }
static uint32_t rng = 1;
static double noise(void) { rng = rng * 1664525u + 1013904223u; return (double)(int32_t)rng / 2147483648.0; }

static void groove(int16_t *out)
{
    static double mix[NS];
    const int six = SR * 60 / 120 / 4;                    /* a sixteenth at 120 bpm */
    static const int bass[16] = { 45, 45, 57, 45, 43, 43, 55, 43, 41, 41, 53, 41, 43, 45, 55, 47 };
    static const int pads[4][3] = { { 57, 60, 64 }, { 55, 59, 62 }, { 53, 57, 60 }, { 55, 59, 64 } };
    double ph = 0, lp = 0, padlp = 0, pph[3] = { 0, 0.3, 0.6 }, hp_n = 0, kph = 0;
    for (int i = 0; i < NS; i++) {
        const int st = i / six, at = i % six, bar = st / 16;
        /* bass: a saw through a low-pass that closes after each note */
        const double f = hz(bass[st % 16]);
        ph += f / SR; if (ph >= 1) ph -= 1;
        const double saw = 2 * ph - 1, cut = 200 + 2200 * exp(-at / (0.06 * SR));
        lp += (saw - lp) * (1 - exp(-2 * M_PI * cut / SR));
        double s = 0.42 * lp * (at < six - 200 ? 1 : (six - at) / 200.0);
        /* pad: three saws, a bar each */
        double pad = 0;
        for (int k = 0; k < 3; k++) { pph[k] += hz(pads[bar % 4][k]) * 1.002 / SR; if (pph[k] >= 1) pph[k] -= 1; pad += 2 * pph[k] - 1; }
        padlp += (pad - padlp) * (1 - exp(-2 * M_PI * 1200.0 / SR));
        s += 0.10 * padlp;
        /* drums: kick on 1 and 3 (and a ghost), snare on 2 and 4, closed hats on the eighths */
        const int beat16 = st % 16;
        if (beat16 == 0 || beat16 == 8 || beat16 == 10) {
            if (at == 0) kph = 0;
            const double t = at / (double)SR, kf = 48 + 110 * exp(-t / 0.035);
            kph += kf / SR; s += 0.62 * sin(2 * M_PI * kph) * exp(-t / 0.22);
        }
        if (beat16 == 4 || beat16 == 12) {
            const double t = at / (double)SR, n = noise();
            hp_n = n - hp_n * 0.2;
            s += (0.26 * hp_n * exp(-t / 0.09) + 0.18 * sin(2 * M_PI * 185 * t) * exp(-t / 0.05));
        }
        if (beat16 % 2 == 0) { const double t = at / (double)SR; s += 0.07 * (noise() - 0.6 * noise()) * exp(-t / 0.018); }
        mix[i] = s;
    }
    double pk = 0; for (int i = 0; i < NS; i++) if (fabs(mix[i]) > pk) pk = fabs(mix[i]);
    for (int i = 0; i < NS; i++) out[i] = (int16_t)lrint(mix[i] / pk * 0.6 * 32767);   /* peaks at -4.4 dBFS */
}


/* loudness as the ear hears it (ITU-R BS.1770's K-weighting: a +4 dB shelf over ~1.7 kHz and a 38 Hz high-pass), the mean
 * square of samples n0..n1 in dB */
static void kweight(const int16_t *x, double *out, int n1)   /* the K-weighted signal, out[0..n1) */
{
    double b[2][3], a[2][3];
    {   const double G = 3.99984385397, Q = 0.7071752369554193, fc = 1681.9744509555319, A = pow(10, G / 40), w = 2 * M_PI * fc / SR,
            al = sin(w) / (2 * Q), c = cos(w), r = 2 * sqrt(A) * al;
        b[0][0] = A * ((A + 1) + (A - 1) * c + r); b[0][1] = -2 * A * ((A - 1) + (A + 1) * c); b[0][2] = A * ((A + 1) + (A - 1) * c - r);
        a[0][0] = (A + 1) - (A - 1) * c + r; a[0][1] = 2 * ((A - 1) - (A + 1) * c); a[0][2] = (A + 1) - (A - 1) * c - r; }
    {   const double Q = 0.5003270373253953, fc = 38.13547087613982, w = 2 * M_PI * fc / SR, al = sin(w) / (2 * Q), c = cos(w);
        b[1][0] = (1 + c) / 2; b[1][1] = -(1 + c); b[1][2] = (1 + c) / 2; a[1][0] = 1 + al; a[1][1] = -2 * c; a[1][2] = 1 - al; }
    double z[2][4] = { { 0 } };
    for (int i = 0; i < n1; i++) {
        double v = x[i] / 32768.0;
        for (int s = 0; s < 2; s++) {   /* direct form I */
            const double y = (b[s][0] * v + b[s][1] * z[s][0] + b[s][2] * z[s][1] - a[s][1] * z[s][2] - a[s][2] * z[s][3]) / a[s][0];
            z[s][1] = z[s][0]; z[s][0] = v; z[s][3] = z[s][2]; z[s][2] = y; v = y;
        }
        out[i] = v;
    }
}
__attribute__((unused)) static double kweight_db(const int16_t *x, int n0, int n1)
{
    static double y[NS]; kweight(x, y, n1);
    double e = 0; for (int i = n0; i < n1; i++) e += y[i] * y[i];
    return 10 * log10(e / (n1 - n0) + 1e-20);
}
