// SPDX-License-Identifier: MIT
// Copyright (c) 2026 David Baghurst
//
// chaos_core TUNE test -- is the knob a fine tune, even and steady? Host build.
//
// Drives chaos_core::TuneKnob with a pot as the firmware sees it (0..1, with the
// Teensy's 10-bit steps and a count or two of noise) at a 1 ms control tick, and
// checks what the header promises:
//
//   range    the centre is C3, fully down two semitones below it, fully up two above
//   rest     a noisy pot at rest holds its pitch within a cent and a half, for a minute
//   sweep    a 3 s sweep follows the pot (within 10 cents), and its pitch never moves
//            more than a cent in a tick: no jumps, and nowhere it sticks
//   even     a tenth of the pot is 40 cents wherever it is on the travel
//   nudge    a turn of 1% of the pot is felt: the pitch moves 4 cents
//
// Build:
//   g++ -O2 -std=c++17 -I common/chaos_core/include
//       common/chaos_core/tools/tunetest.cpp -o /tmp/tunetest && /tmp/tunetest
//   (one line; split here for readability)

#include "chaos_core/TuneKnob.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>

using namespace chaos_core;

namespace {

int fails = 0;
void check(bool ok, const char* what, double got) {
    std::printf("  %-4s %s (%.3f)\n", ok ? "ok" : "FAIL", what, got);
    if (!ok) fails++;
}

// The pot as the Teensy reads it: 1023 steps, +-2 counts of noise, then its 0.2 EMA.
struct Pot {
    float ema = -1.0f;
    float read(float pos) {
        const float noise = (float)(std::rand() % 5 - 2);
        float raw = std::round(pos * 1023.0f) + noise;
        raw = raw < 0.0f ? 0.0f : (raw > 1023.0f ? 1023.0f : raw);
        if (ema < 0.0f) ema = raw;
        ema += (raw - ema) * 0.2f;
        return ema / 1023.0f;
    }
};

double cents(float hz, float ref) { return 1200.0 * std::log2((double)hz / ref); }

}  // namespace

int main() {
    std::srand(1);
    const float c3 = TuneKnob::kCentreHz;

    std::printf("range\n");
    { TuneKnob k; const double c = cents(k.update(0.5f, 1.0f), c3);
      check(std::fabs(c) < 0.01, "the centre is C3, cents off", c); }
    { TuneKnob k; const double c = cents(k.update(0.0f, 1.0f), c3);
      check(std::fabs(c + 200.0) < 0.01, "fully down, cents from C3", c); }
    { TuneKnob k; const double c = cents(k.update(1.0f, 1.0f), c3);
      check(std::fabs(c - 200.0) < 0.01, "fully up, cents from C3", c); }

    std::printf("rest: a noisy pot at 62%% of its travel, one minute\n");
    {
        TuneKnob k; Pot p;
        float lo = 1e9f, hi = 0.0f;
        for (int t = 0; t < 60000; t++) {
            const float hz = k.update(p.read(0.62f), 1.0f);
            if (t > 1000) { lo = std::fmin(lo, hz); hi = std::fmax(hi, hz); }
        }
        check(cents(hi, lo) < 1.5, "pitch spread, cents", cents(hi, lo));
        check(std::fabs(cents(0.5f * (lo + hi), c3) - 48.0) < 1.0, "cents above C3 (48 asked for)", cents(0.5f * (lo + hi), c3));
    }

    std::printf("sweep: bottom to top in 3 s\n");
    {
        TuneKnob k; Pot p;
        for (int t = 0; t < 1000; t++) k.update(p.read(0.0f), 1.0f);
        const int n = 3000;
        double worstLag = 0.0, worstStep = 0.0;
        float prev = k.update(p.read(0.0f), 1.0f);
        for (int t = 0; t < n; t++) {
            const float pos = (float)t / n;
            const float hz = k.update(p.read(pos), 1.0f);
            worstStep = std::fmax(worstStep, std::fabs(cents(hz, prev)));
            worstLag  = std::fmax(worstLag, std::fabs(100.0 * k.semitones() - (400.0 * pos - 200.0)));
            prev = hz;
        }
        check(worstLag < 10.0, "furthest from the pot, cents", worstLag);
        check(worstStep < 1.0, "largest move in one tick, cents", worstStep);
    }

    std::printf("even: a tenth of the pot, at three places\n");
    for (float at : {0.05f, 0.45f, 0.85f}) {
        TuneKnob k; Pot p;
        float a = 0.0f, b = 0.0f;
        for (int t = 0; t < 2000; t++) a = k.update(p.read(at), 1.0f);
        for (int t = 0; t < 2000; t++) b = k.update(p.read(at + 0.1f), 1.0f);
        check(std::fabs(cents(b, a) - 40.0) < 1.5, "cents moved (40 asked for)", cents(b, a));
    }

    std::printf("nudge: 1%% of the pot\n");
    {
        TuneKnob k; Pot p;
        float a = 0.0f, b = 0.0f;
        for (int t = 0; t < 2000; t++) a = k.update(p.read(0.50f), 1.0f);
        for (int t = 0; t < 2000; t++) b = k.update(p.read(0.51f), 1.0f);
        check(std::fabs(cents(b, a) - 4.0) < 1.5, "cents moved (4 asked for)", cents(b, a));
    }

    std::printf("\n%s (%d failure%s)\n", fails ? "FAIL" : "PASS", fails, fails == 1 ? "" : "s");
    return fails ? 1 : 0;
}
