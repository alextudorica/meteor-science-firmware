#pragma once

// The science gamma table and its inverse, free of any vendor call so that
// tools/science/gamma_decode_test.sh can run the same code on the build host.

#include <math.h>

#ifndef V3_ISP_GAMMA_NODES
#define V3_ISP_GAMMA_NODES 257
#endif

// Input codes between two nodes (12-bit input over 256 segments)
#define SCI_GAMMA_STEP (4096.0 / (V3_ISP_GAMMA_NODES - 1))

// Gamma 0.5 measured from black level `ped`: node i holds
// round(4095 * sqrt((16 i - ped) / (4096 - ped))), 0 at and below ped.
static inline void sci_gamma_table(unsigned short *t, int ped)
{
    for (int i = 0; i < V3_ISP_GAMMA_NODES; i++) {
        double in = i * SCI_GAMMA_STEP;
        double x = (in - ped) / (4096.0 - ped);
        t[i] = (unsigned short)lround(4095.0 * sqrt(x < 0 ? 0 : x > 1 ? 1 : x));
    }
    t[V3_ISP_GAMMA_NODES - 1] = 4095;
}

// Relative linear light (0 at code 0, 1 at code 255) of each 8-bit output code
// for a gamma table of V3_ISP_GAMMA_NODES nodes. The ISP joins the nodes with
// straight lines, so the curve it applies is a chord per segment, not the
// square root the nodes were taken from: the first segment above the black
// level is linear, and inside every other segment the slope is constant.
// Decoding such codes as code^2 misreads faint light by up to the difference
// between a chord's slope and the square root's. Codes are taken as full
// range, code c = 12-bit output c * 4095 / 255.
static inline void sci_gamma_decode(const unsigned short *t, double *lin)
{
    int i = 0;
    for (int c = 0; c < 256; c++) {
        double y = c * 4095.0 / 255.0;
        // last node at or below y; among equal nodes (the flat run below the
        // black level) the last one, where the curve starts to rise
        while (i < V3_ISP_GAMMA_NODES - 2 && t[i + 1] <= y) i++;
        double span = (double)t[i + 1] - (double)t[i];
        double f = span > 0 ? (y - t[i]) / span : 0.0;
        if (f > 1) f = 1;
        lin[c] = SCI_GAMMA_STEP * (i + f);
    }
    double lo = lin[0], range = lin[255] - lin[0];
    for (int c = 0; c < 256; c++)
        lin[c] = range > 0 ? (lin[c] - lo) / range : c / 255.0;
}
