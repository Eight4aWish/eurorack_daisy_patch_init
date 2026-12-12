// SPDX-License-Identifier: MIT
// Copyright (c) 2026 David Baghurst
//
// chaos_core tuning walk -- with TUNE left alone, does a model stay on its note as
// CHAOS and CHAR are turned? Host build.
//
// Plays one note (220 Hz) at 81 knob positions, 9 CHAOS x 9 CHAR from 5% to 95% of
// each pot, at TAME 0, 0.5 and 1, and measures the pitch heard with McLeod's
// method (measure.h), searching 2.5 octaves either side of the note so an octave
// or a twelfth below is found and not missed. One CSV row per model and TAME:
//
//   clear       positions with a clear pitch: clarity 0.8 or more
//   onNote      of those, within 50 cents of the note asked for
//   octDown     of those, within 50 cents of the octave below (a period doubled)
//   other       the rest of the clear ones: a twelfth or two octaves below where a
//               period tripled or quadrupled, or off by no musical interval
//   median, p10, p90   of the clear positions' cents from the note
//   holds       clear positions within 50 cents of that median: how many would
//               keep their tuning against each other, whatever the offset
//
// A report, not a pass or fail: which models the TUNE knob can tune, and where a
// pitch table follows zero crossings to somewhere the ear does not (docs/SECRET.md,
// "Tuning by the knob"). The step caps are lifted, as in tametest.
//
// Build:
//   g++ -O2 -std=c++17 -I common/chaos_core/include
//       common/chaos_core/tools/tunewalk.cpp common/chaos_core/src/Registry.cpp
//       -o /tmp/tunewalk && /tmp/tunewalk
//   (one line; split here for readability; about two minutes)

#include "models.h"
#include "measure.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace chaos_core;
using namespace chaos_core::measure;

int main() {
    const float hz = 220.0f;
    const float tames[] = {0.0f, 0.5f, 1.0f};
    const int G = 9;
    std::printf("model,tame,clear,onNote,octDown,other,median,p10,p90,holds\n");
    for (int ai = 0; ai < nModels(); ai++) {
        ChaosBase* a = model(ai);
        const float cap = a->maxStepsPerSecond;
        a->maxStepsPerSecond = 1.0e9f;
        for (float tame : tames) {
            std::vector<float> cl;
            int onNote = 0, octDown = 0;
            for (int i = 0; i < G; i++) for (int j = 0; j < G; j++) {
                const float chaos = a->chaosMin + (a->chaosMax - a->chaosMin) * (0.05f + 0.9f * i / (G - 1));
                const float charV = a->charMin + (a->charMax - a->charMin) * (0.05f + 0.9f * j / (G - 1));
                const Result r = play(a, chaos, charV, hz, tame, nullptr, 0.18f, 6.0f);
                if (r.clarity < 0.8f) continue;
                cl.push_back(r.cents);
                if (std::fabs(r.cents) <= 50.0f) onNote++;
                else if (std::fabs(r.cents + 1200.0f) <= 50.0f) octDown++;
            }
            std::sort(cl.begin(), cl.end());
            const int n = (int)cl.size();
            float med = 0.0f, p10 = 0.0f, p90 = 0.0f;
            int holds = 0;
            if (n) {
                med = cl[n / 2]; p10 = cl[n / 10]; p90 = cl[std::min(n - 1, (n * 9) / 10)];
                for (float c : cl) if (std::fabs(c - med) <= 50.0f) holds++;
            }
            std::printf("%s,%.1f,%d,%d,%d,%d,%.0f,%.0f,%.0f,%d\n", a->name, tame, n, onNote, octDown,
                        n - onNote - octDown, med, p10, p90, holds);
            std::fflush(stdout);
        }
        a->maxStepsPerSecond = cap;
    }
    return 0;
}
