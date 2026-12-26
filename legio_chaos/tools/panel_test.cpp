// SPDX-License-Identifier: MIT
// Copyright (c) 2026 David Baghurst
//
// legio_chaos on a computer: the panel and the voice (src/engine.cpp) driven block
// by block as the board drives them, with no hardware. `make test-host`.
//
// It checks what the panel does, not how it sounds: the drone before the first
// gate, the envelope after it, mute and unmute, the banks wrapping, CHAR, TUNE and
// the envelope menu by the LEDs they light, and every model kept finite across its
// knobs and the V/OCT range.

#include "engine.h"

#include <cmath>
#include <cstdio>

using namespace secret_legio;

namespace {

constexpr int   kN  = 24;
constexpr float kSr = 48000.0f;
int fails = 0;

void Check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) fails++;
}

bool Same(Rgb a, Rgb b) { return a.r == b.r && a.g == b.g && a.b == b.b; }
bool Off(Rgb a) { return a.r == 0 && a.g == 0 && a.b == 0; }

Panel Base() {
    Panel p{};
    p.k1 = 0.5f; p.k2 = 0.0f; p.voct = 0.0f;
    p.swl = 1; p.swr = 1;
    p.detents = 0; p.press = false; p.gate = false;
    return p;
}

struct Run { float rms; bool finite; Leds leds; };

// Play `ms` with the panel held. The first block alone carries the clicks and the
// press, which are then spent: cleared in the caller's panel too.
Run Play(Panel& p, float ms) {
    float l[kN], r[kN];
    Run out{0.0f, true, {}};
    double sum = 0.0;
    long count = 0;
    const int blocks = (int)(ms / 1000.0f * kSr / kN);
    for (int b = 0; b < blocks; b++) {
        out.leds = block(p, l, r, kN);
        p.detents = 0;
        p.press   = false;
        for (int i = 0; i < kN; i++) {
            if (!std::isfinite(l[i]) || !std::isfinite(r[i])) out.finite = false;
            sum += (double)l[i] * l[i] + (double)r[i] * r[i];
            count += 2;
        }
    }
    out.rms = count ? (float)std::sqrt(sum / (double)count) : 0.0f;
    return out;
}

constexpr Rgb kOrange = {0xFF, 0x60, 0x00}, kYellow = {0xFF, 0xFF, 0x40}, kTeal = {0x00, 0xFF, 0xC0};
constexpr Rgb kRed = {0xFF, 0x00, 0x00}, kGreen = {0x00, 0xFF, 0x00};

}  // namespace

int main() {
    init(kSr, 480.0e6f);
    Panel p = Base();

    // Drone until the first gate.
    Run r = Play(p, 1000.0f);
    Check(r.finite && r.rms > 0.01f, "no gate yet: the voice drones");
    Check(Same(r.leds.left, kOrange), "left LED: Rossler's orange, the first pitched model");
    Check(Off(r.leds.right), "right LED: dark while droning");

    // The first gate hands the VCA to the envelope; after it, silence.
    p.gate = true;
    r = Play(p, 200.0f);
    Check(r.rms > 0.01f, "a gate: the note sounds");
    p.gate = false;
    Play(p, 2000.0f);
    r = Play(p, 200.0f);
    Check(r.rms < 0.001f, "after the gate and its release: silent");

    // Mute, then unmute: the drone comes back until the next gate.
    p.press = true;
    Play(p, 50.0f);
    r = Play(p, 200.0f);
    Check(r.rms < 1.0e-4f && Same(r.leds.right, kRed), "a press mutes, and the right LED goes red");
    p.press = true;
    Play(p, 50.0f);
    r = Play(p, 500.0f);
    Check(r.rms > 0.01f && !Same(r.leds.right, kRed), "a second press unmutes: drone again, no gate needed");

    // The banks: one model a click, wrapping; a flip jumps to the bank's last model.
    p.swl = 2; p.detents = 13;
    r = Play(p, 100.0f);
    Check(Same(r.leds.left, kYellow), "pitched, 13 clicks on from slot 0: slot 1, Van der Pol's yellow");
    p.swl = 0;
    r = Play(p, 100.0f);
    Check(Same(r.leds.left, kOrange), "flip down: the wild bank, at its slot 0, Genesio-Tesi's orange");
    p.detents = -1;
    r = Play(p, 100.0f);
    Check(Same(r.leds.left, kTeal), "one click back from slot 0: slot 11, Hindmarsh-Rose's teal");
    p.swl = 2;
    r = Play(p, 100.0f);
    Check(Same(r.leds.left, kYellow), "flip up: back to the pitched bank where it was left");

    // CHAR, with the left switch in the middle: the right LED shows it for a second.
    p.swl = 1; p.detents = 3;
    r = Play(p, 100.0f);
    Check(!Off(r.leds.right) && r.leds.right.b > r.leds.right.r, "CHAR turned: the right LED shows it, blue");
    r = Play(p, 1100.0f);
    Check(Off(r.leds.right), "a second later: dark again (droning)");
    Check(Same(r.leds.left, kYellow), "CHAR left the model alone");

    // TUNE, right switch up.
    p.swr = 2;
    r = Play(p, 50.0f);
    Check(Same(r.leds.right, kGreen), "TUNE at C3: green");
    p.detents = 10;
    r = Play(p, 50.0f);
    Check(!Same(r.leds.right, kGreen) && r.leds.right.r > 0, "TUNE ten clicks up: amber");
    p.press = true;
    r = Play(p, 50.0f);
    Check(Same(r.leds.right, kGreen), "a press: back to C3");
    p.detents = 500;
    r = Play(p, 50.0f);
    Check(r.leds.right.r == 0xFF, "TUNE stops at a whole tone: full brightness");
    p.press = true;
    Play(p, 50.0f);

    // The envelope menu, right switch down: AD, a press, SR.
    p.swr = 0;
    r = Play(p, 50.0f);
    Check(r.leds.right.r > 0 && r.leds.right.b == 0, "envelope menu: AD, yellow");
    p.press = true;
    r = Play(p, 50.0f);
    Check(r.leds.right.b > 0 && r.leds.right.r == 0, "a press: SR, blue");
    p.press = true;
    Play(p, 50.0f);
    p.swr = 1;

    // Every model, finite across its knobs, TAME and the V/OCT range, droning.
    const float knobs[] = {0.0f, 0.5f, 1.0f};
    const float tames[] = {0.0f, 1.0f};
    const float volts[] = {-2.0f, 0.0f, 3.0f, 5.0f};
    bool allFinite = true, allSound = true;
    int quiet = 0;
    for (int list = 0; list < 2; list++) {
        p.swl = list == 0 ? 2 : 0;
        Play(p, 25.0f);
        for (int slot = 0; slot < 12; slot++) {
            for (float k1 : knobs)
                for (float k2 : tames)
                    for (float v : volts) {
                        p.k1 = k1; p.k2 = k2; p.voct = v;
                        r = Play(p, 150.0f);
                        if (!r.finite) allFinite = false;
                        if (!(r.rms > 1.0e-4f)) { allSound = false; quiet++; }
                    }
            p.detents = 1;
            Play(p, 25.0f);
        }
    }
    Check(allFinite, "all 24 models finite at every corner tried (CHAOS 0/0.5/1, TAME 0/1, -2 to +5 V)");
    std::printf("      %d of %d corners near silent (a model can sit at a fixed point)\n", quiet, 24 * 3 * 2 * 4);
    (void)allSound;

    std::printf("\n%s: %d failed\n", fails ? "FAIL" : "PASS", fails);
    return fails ? 1 : 0;
}
