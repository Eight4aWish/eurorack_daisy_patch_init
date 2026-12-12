// SPDX-License-Identifier: MIT
// Copyright (c) 2026 David Baghurst
//
// chaos_core TUNE test -- does the knob sweep smoothly and stop on a note? Host build.
//
// Drives chaos_core::TuneKnob with a pot as the firmware sees it (0..1, with the
// Teensy's 10-bit steps and a count or two of noise) at a 1 ms control tick, and
// checks what the header promises:
//
//   range    fully down is 55 Hz, fully up 440 Hz
//   rest     a noisy pot at rest plays one pitch, exactly on a semitone, for a minute
//   sweep    a 3 s sweep follows the pot (within a semitone), never settles on the
//            way, and its pitch never moves more than 12 cents in a tick: no jumps
//   stop     after a sweep the pitch is on the nearest semitone within half a second
//   nudge    a turn of a third of a semitone is felt: the pitch leaves its note
//   slow     a full sweep over 20 s still never settles on the way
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
    const float semi = 1.0f / TuneKnob::kSemitones;

    std::printf("range\n");
    { TuneKnob k; check(std::fabs(cents(k.update(0.0f, 1.0f), 55.0f)) < 0.01, "fully down is 55 Hz, cents off", cents(k.update(0.0f, 1.0f), 55.0f)); }
    { TuneKnob k; check(std::fabs(cents(k.update(1.0f, 1.0f), 440.0f)) < 0.01, "fully up is 440 Hz, cents off", cents(k.update(1.0f, 1.0f), 440.0f)); }

    std::printf("rest: a noisy pot at 12.4 semitones, one minute\n");
    {
        TuneKnob k; Pot p;
        float lo = 1e9f, hi = 0.0f;
        for (int t = 0; t < 60000; t++) {
            const float hz = k.update(p.read(12.4f * semi), 1.0f);
            if (t > 1000) { lo = std::fmin(lo, hz); hi = std::fmax(hi, hz); }
        }
        check(cents(hi, lo) < 0.01, "pitch spread, cents", cents(hi, lo));
        check(std::fabs(cents(lo, 110.0f)) < 0.01, "on A2 (110 Hz), cents off", cents(lo, 110.0f));
    }

    for (int secs : {3, 20}) {
        std::printf("%s: bottom to top in %d s, then held\n", secs == 3 ? "sweep" : "slow", secs);
        TuneKnob k; Pot p;
        for (int t = 0; t < 1000; t++) k.update(p.read(0.0f), 1.0f);
        const int n = secs * 1000;
        double worstLag = 0.0, worstStep = 0.0; int settledOnTheWay = 0;
        float prev = k.update(p.read(0.0f), 1.0f);
        for (int t = 0; t < n; t++) {
            const float pos = (float)t / n;
            const float hz = k.update(p.read(pos), 1.0f);
            worstStep = std::fmax(worstStep, std::fabs(cents(hz, prev)));
            worstLag  = std::fmax(worstLag, std::fabs(k.semitones() - pos * TuneKnob::kSemitones));
            if (t > 400 && k.settled()) settledOnTheWay++;
            prev = hz;
        }
        check(worstLag < 1.0, "furthest from the pot, semitones", worstLag);
        check(worstStep < 12.0, "largest move in one tick, cents", worstStep);
        check(settledOnTheWay == 0, "ticks settled on the way", settledOnTheWay);
        if (secs == 3) {
            float hz = 0.0f;
            for (int t = 0; t < 500; t++) hz = k.update(p.read(1.0f), 1.0f);
            check(std::fabs(cents(hz, 440.0f)) < 0.5, "half a second after the stop, cents off A4", cents(hz, 440.0f));
            check(k.settled(), "settled", k.settled());
        }
    }

    std::printf("stop: from 20.0 to 23.6 semitones, then held\n");
    {
        TuneKnob k; Pot p;
        for (int t = 0; t < 1000; t++) k.update(p.read(20.0f * semi), 1.0f);
        float hz = 0.0f;
        for (int t = 0; t < 300; t++) hz = k.update(p.read((20.0f + 3.6f * t / 300.0f) * semi), 1.0f);
        for (int t = 0; t < 500; t++) hz = k.update(p.read(23.6f * semi), 1.0f);
        const float want = 55.0f * std::exp2(24.0f / 12.0f);
        check(std::fabs(cents(hz, want)) < 0.5, "on the nearest semitone (24), cents off", cents(hz, want));
    }

    std::printf("nudge: settled at 12.0, turned a third of a semitone\n");
    {
        TuneKnob k; Pot p;
        for (int t = 0; t < 1000; t++) k.update(p.read(12.0f * semi), 1.0f);
        bool left = false;
        for (int t = 0; t < 100; t++) { k.update(p.read(12.35f * semi), 1.0f); left |= !k.settled(); }
        check(left, "the pitch left its note", left);
    }

    std::printf("\n%s (%d failure%s)\n", fails ? "FAIL" : "PASS", fails, fails == 1 ? "" : "s");
    return fails ? 1 : 0;
}
