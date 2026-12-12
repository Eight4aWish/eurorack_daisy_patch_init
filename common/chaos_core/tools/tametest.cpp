// SPDX-License-Identifier: MIT
// Copyright (c) 2026 David Baghurst
//
// chaos_core TAME test — does the voice play the note it is asked for? Host build.
//
// Renders chaos_core::Voice through setPitch() at 48 kHz and measures the pitch
// of the L output with the McLeod pitch method (normalised square difference):
//
//   zc       1200 log2(rate / target), rate from the interpolated upward zero
//            crossings of L. The lock measure: a phase-locked voice reads 0
//            exactly, however chaotic its waveform.
//   mpm      the same from McLeod's method, the median over four windows. The
//            measure where X may cross zero more than once a cycle (Lorenz's X
//            can switch lobes twice in one). It reads a period-2 waveform --
//            alternating big and small loops -- as the octave below, which is
//            strictly its period but not what zc hears.
//   clarity  the NSDF peak height, 0..1. 1 is exactly periodic; ~0.8 is a clear
//            pitch with roughness; below ~0.6 the pitch is weak or gone.
//
// Each cell is the median |zc| and |mpm| and the mean clarity over three CHAOS
// settings (30%, 60%, 90% of the pot) at mid CHAR. McLeod's period search is
// limited to +-1.3 octaves of the target.
//
// Pass/fail (exit status 1 on any failure). TAME is delayed feedback (Voice.h)
// and promises no lock: how clean each model gets is a finding and an ear
// decision, reported, not judged. What is checked: a model whose gain is zero
// (tameGain: Lorenz, Chua, Lorenz-Lu-Chen) plays bit-identically at every TAME --
// the knob must leave it free, not nearly so.
//
// Build:
//   g++ -O2 -std=c++17 -I common/chaos_core/include
//       common/chaos_core/tools/tametest.cpp common/chaos_core/src/Registry.cpp
//       -o /tmp/tametest && /tmp/tametest
//   (one line; split here for readability)
//
// Args: [algo index]   (default: every algorithm)

#include "models.h"   // the shipping six, plus candidates with -DCHAOS_CANDIDATES
#include "measure.h"  // the pitch estimators

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace chaos_core;
using namespace chaos_core::measure;

namespace {

constexpr float kPitches[] = {55.0f, 110.0f, 220.0f, 440.0f, 880.0f};
constexpr float kTames[]   = {0.0f, 0.125f, 0.25f, 0.375f, 0.5f, 0.625f, 0.75f, 0.875f, 1.0f};
constexpr float kChaosN[]  = {0.3f, 0.6f, 0.9f};

}  // namespace

int main(int argc, char** argv) {
    int only = -1;
    if (argc > 1) only = std::atoi(argv[1]);

    int fails = 0;

    for (int ai = 0; ai < nModels(); ai++) {
        if (only >= 0 && ai != only) continue;
        ChaosBase* a = model(ai);
        // This tests TAME, not the chip. maxStepsPerSecond is a per-board CPU
        // limit, measured by Secret's `make BENCH=1`. On the Alchemy Lab it puts
        // the top of some models below this test's 880 Hz (Hindmarsh-Rose ~200 Hz
        // at mid settings), where the note plateaus by design. Lifted here so a
        // failure means TAME, not the cap. Host only; restored after.
        const float cap = a->maxStepsPerSecond;
        a->maxStepsPerSecond = 1.0e9f;
        struct Restore { ChaosBase* a; float cap; ~Restore() { a->maxStepsPerSecond = cap; } } restore{a, cap};
        static const char* kClass[] = {"coherent", "forced", "incoherent"};
        std::printf("\n%s  [%s, gain %.2f on variable %d]  |zc| |mpm| cents, clarity\n  TAME ", a->name,
                    kClass[a->pitchClass], a->tameGain, a->tameVar);
        for (float hz : kPitches) std::printf("  %9.0f Hz  ", hz);
        std::printf("\n");
        const float charV = 0.5f * (a->charMin + a->charMax);
        if (!(a->tameGain > 0.0f)) {
            // No push: TAME must change nothing at all.
            const float chaos = 0.5f * (a->chaosMin + a->chaosMax);
            std::vector<float> free, full;
            play(a, chaos, charV, 220.0f, 0.0f, &free);
            play(a, chaos, charV, 220.0f, 1.0f, &full);
            const bool same = (free == full);
            if (!same) fails++;
            std::printf("  TAME 1 against TAME 0: %s\n", same ? "bit-identical" : "DIFFERS!");
        }
        for (float tame : kTames) {
            std::printf("  %4.2f", tame);
            for (float hz : kPitches) {
                std::vector<float> cents, zcs;
                float clar = 0.0f;
                for (float cn : kChaosN) {
                    const float chaos = a->chaosMin + (a->chaosMax - a->chaosMin) * cn;
                    const Result r = play(a, chaos, charV, hz, tame);
                    cents.push_back(std::fabs(r.cents));
                    zcs.push_back(std::fabs(r.zcCents));
                    clar += r.clarity;
                }
                std::sort(cents.begin(), cents.end());
                std::sort(zcs.begin(), zcs.end());
                const float c = cents[1];
                clar /= 3.0f;
                std::printf("  %4.0f %4.0f %4.2f ", std::min(zcs[1], 9999.0f), c, clar);
            }
            std::printf("\n");
        }
    }
    std::printf("\n%s (%d failure%s)\n", fails ? "FAIL" : "PASS", fails, fails == 1 ? "" : "s");
    return fails ? 1 : 0;
}
