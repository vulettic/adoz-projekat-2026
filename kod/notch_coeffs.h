#ifndef NOTCH_COEFFS_H
#define NOTCH_COEFFS_H

/*
 * Notch filtri (IIR 2. reda) za sinus f3 = 2000 Hz, fs = 48000 Hz
 * W0 = 2*pi*f3/fs = 15 stepeni, cos(W0) = 0.965926
 * Raspored: [b0, b1/2, b2, a0, a1/2, a2], format Q15 (x 32767)
 */

#include <stdint.h>

static int16_t notch_2000Hz_r090[6] = { 32767, -31650, 32767, // brojioci (nule)
                                        32767, -28485, 26541}; //imenioci (polovi)

static int16_t notch_2000Hz_r095[6] = { 32767, -31650, 32767,
                                        32767, -30068, 29572 };

static int16_t notch_2000Hz_r098[6] = { 32767, -31650, 32767,
                                        32767, -31017, 31469 };

static int16_t notch_2000Hz_r099[6] = { 32767, -31650, 32767,
                                        32767, -31334, 32115 };

static int16_t notch_2000Hz_r099_4th[2][6] = {
    { 32767, -31650, 32767, 32767, -31334, 32115 },
    { 32767, -31650, 32767, 32767, -31334, 32115 } };

static int16_t notch_2000Hz_r099_6th[3][6] = {
    { 32767, -31650, 32767, 32767, -31334, 32115 },
    { 32767, -31650, 32767, 32767, -31334, 32115 },
    { 32767, -31650, 32767, 32767, -31334, 32115 }
};
#endif