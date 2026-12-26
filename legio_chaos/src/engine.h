#pragma once
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 David Baghurst
//
// Secret on the Legio: the panel and the voice, with no board code in it.
//
// legio_secret.cpp is Noise Engineering's board (open-legio) and nothing else; it
// hands this one block's controls and takes back a block of samples and two LED
// colours. The split is about compiler flags, not tidiness: the board is built with
// open-legio's own flags, -ffast-math among them, and this half with the Alchemy
// Lab's, because chaos_core's divergence guard tests isfinite(), which -ffast-math
// lets the compiler assume is always true.

#include <stdint.h>

namespace secret_legio {

// One block's controls, read by the board just before the block.
struct Panel {
    float   k1, k2;     // knobs 1 and 2, each summed with its CV jack in hardware, 0..1
    float   voct;       // the Enc CV jack, volts, calibrated by the board to 1 V/oct
    int32_t swl, swr;   // switches: 0 down, 1 middle, 2 up
    int32_t detents;    // encoder clicks this block, positive clockwise
    bool    press;      // the encoder was pressed this block
    bool    gate;       // the FSU jack is high
};

struct Rgb { uint8_t r, g, b; };

struct Leds { Rgb left, right; };

// Once, before audio starts: the sample rate, and the CPU clock for the load governor.
void init(float sampleRate, float cpuHz);

// One block: the controls in, n samples of each channel out, nominally -1..+1.
Leds block(const Panel& p, float* outL, float* outR, int n);

}  // namespace secret_legio
