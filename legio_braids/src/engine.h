#pragma once
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 David Baghurst
//
// Braids on the Legio: the panel and the voice, with no board code in it.
//
// legio_braids.cpp is Noise Engineering's board (open-legio) and nothing else; it
// hands this one block's controls and takes back a block of samples and two LED
// colours. The split is about compiler flags: the board is built with open-legio's
// own, -ffast-math among them, and Braids with the flags Joy builds it with, so
// the oscillator is compiled here exactly as it is on the patch.Init.

#include <stdint.h>

namespace braids_legio {

// Braids' own block, and the rate its tables are worked out for: at 48 kHz every
// model plays an octave sharp.
constexpr int   kBlockSize  = 24;
constexpr float kSampleRate = 96000.0f;

// One block's controls, read by the board just before the block.
struct Panel {
    float   k1, k2;     // knobs 1 and 2, each summed with its CV jack in hardware, 0..1
    float   voct;       // the Enc CV jack, volts, calibrated by the board to 1 V/oct
    float   fm;         // In L, the last block's mean, -1..+1 of full scale
    int32_t swl, swr;   // switches: 0 down, 1 middle, 2 up
    int32_t detents;    // encoder clicks this block, positive clockwise
    bool    press;      // the encoder was pressed this block
    bool    gate;       // the FSU jack is high
};

struct Rgb { uint8_t r, g, b; };

struct Leds { Rgb left, right; };

// Once, before audio starts.
void init(float sampleRate);

// One block: the controls in, n (at most kBlockSize) samples out, -1..+1.
Leds block(const Panel& p, float* out, int n);

}  // namespace braids_legio
