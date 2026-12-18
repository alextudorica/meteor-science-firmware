// Host-side test of the science gamma table and of the `gamma decode` reply.
// Build and run with tools/science/gamma_decode_test.sh.

#include <stdio.h>
#include <stdlib.h>

#include "v3_science_gamma.h"

// The ISP's forward curve: 12-bit input -> 12-bit output along the chords
static double forward(const unsigned short *t, double in)
{
    double p = in / SCI_GAMMA_STEP;
    int i = (int)p;
    if (i >= V3_ISP_GAMMA_NODES - 1) return t[V3_ISP_GAMMA_NODES - 1];
    return t[i] + (p - i) * ((double)t[i + 1] - t[i]);
}

static int check(int ped)
{
    unsigned short t[V3_ISP_GAMMA_NODES];
    double lin[256];
    int bad = 0;
    sci_gamma_table(t, ped);
    sci_gamma_decode(t, lin);

    if (lin[0] != 0.0 || fabs(lin[255] - 1.0) > 1e-12) bad++;
    for (int c = 1; c < 256; c++)
        if (!(lin[c] > lin[c - 1])) bad++;

    // Round trip: the input the table says code c came from must encode back to c.
    // lin is relative to the input at code 0 (in0) and at code 255 (4096).
    double in0 = 0;
    for (int i = 0; i < V3_ISP_GAMMA_NODES - 1; i++)
        if (t[i + 1] > 0) { in0 = i * SCI_GAMMA_STEP; break; }
    double worst = 0;
    for (int c = 0; c < 256; c++) {
        double in = in0 + lin[c] * (4096.0 - in0);
        double code = forward(t, in) * 255.0 / 4095.0;
        if (fabs(code - c) > worst) worst = fabs(code - c);
    }
    if (worst > 1e-6) bad++;

    // Largest error of the square-root assumption, in percent of the true value,
    // over codes 4..64 (the night sky and faint stars)
    double sq = 0;
    for (int c = 4; c <= 64; c++) {
        double pw = (c / 255.0) * (c / 255.0);
        double e = fabs(pw - lin[c]) / lin[c] * 100.0;
        if (e > sq) sq = e;
    }
    fprintf(stderr, "pedestal %4d: first rising input %.0f, round trip %.2e codes, "
        "code^2 off by up to %.1f%% for codes 4-64: %s\n", ped, in0, worst, sq,
        bad ? "FAIL" : "ok");
    return bad;
}

int main(int argc, char **argv)
{
    int bad = check(0) + check(240) + check(250) + check(2048);
    // The reply for the given pedestal (default 240), as the control server formats it
    int ped = argc > 1 ? atoi(argv[1]) : 240;
    unsigned short t[V3_ISP_GAMMA_NODES];
    double lin[256];
    sci_gamma_table(t, ped);
    sci_gamma_decode(t, lin);
    printf("gamma_decode decode=chord nodes=%d", V3_ISP_GAMMA_NODES);
    for (int c = 0; c < 256; c++) printf(" %.7f", lin[c]);
    printf("\n");
    return bad ? 1 : 0;
}
