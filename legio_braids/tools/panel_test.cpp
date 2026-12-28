// SPDX-License-Identifier: MIT
// Copyright (c) 2026 David Baghurst
//
// legio_braids (Joy on Legio) on a computer: the panel and the voice (src/engine.cpp) driven block
// by block as the board drives them, with no hardware. `make test-host`.
//
// It checks what the panel does, not how it sounds: the drone before the first
// gate, the envelope after it, mute and unmute, the two halves wrapping through
// Joy's banks, FM depth, TUNE and the envelope menu by the LEDs they light (the
// left LED the bank, the right the model, the left dark in an edit mode, both dark
// when muted), the octave each volt gives, FM going where it is sent, and all 48
// models kept finite across their knobs and the V/OCT range.

#include "engine.h"

#include <cmath>
#include <cstdio>

using namespace joy_legio;

namespace {

constexpr int   kN  = kBlockSize;
constexpr float kSr = kSampleRate;
int fails = 0;

void Check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) fails++;
}

bool Same(Rgb a, Rgb b) { return a.r == b.r && a.g == b.g && a.b == b.b; }
bool Off(Rgb a) { return a.r == 0 && a.g == 0 && a.b == 0; }

Panel Base() {
    Panel p{};
    p.k1 = 0.5f; p.k2 = 0.5f; p.voct = 0.0f; p.fm = 0.0f;
    p.swl = 1; p.swr = 1;
    p.detents = 0; p.press = false; p.gate = false;
    return p;
}

struct Run { float rms, peak, hz; bool finite; Leds leds; };

// Play `ms` with the panel held. The first block alone carries the clicks and the
// press, which are then spent: cleared in the caller's panel too. hz counts the
// rising zero crossings, for a model that is a plain wave.
Run Play(Panel& p, float ms) {
    float o[kN];
    Run out{0.0f, 0.0f, 0.0f, true, {}};
    double sum = 0.0;
    long count = 0, rises = 0;
    float prev = 0.0f;
    const int blocks = (int)(ms / 1000.0f * kSr / kN);
    for (int b = 0; b < blocks; b++) {
        out.leds = block(p, o, kN);
        p.detents = 0;
        p.press   = false;
        for (int i = 0; i < kN; i++) {
            if (!std::isfinite(o[i])) out.finite = false;
            sum += (double)o[i] * o[i];
            if (std::fabs(o[i]) > out.peak) out.peak = std::fabs(o[i]);
            if (prev < 0.0f && o[i] >= 0.0f) rises++;
            prev = o[i];
            count++;
        }
    }
    out.rms = count ? (float)std::sqrt(sum / (double)count) : 0.0f;
    out.hz  = count ? (float)rises * kSr / (float)count : 0.0f;
    return out;
}

// Cents between two frequencies.
float Cents(float hz, float ref) { return 1200.0f * std::log2(hz / ref); }

constexpr Rgb kWhite = {0xFF, 0xFF, 0xFF}, kYellow = {0xFF, 0xFF, 0x40}, kOrange = {0xFF, 0x60, 0x00};
constexpr Rgb kRed = {0xFF, 0x00, 0x00}, kGreen = {0x00, 0xFF, 0x60}, kViolet = {0x80, 0x00, 0xFF};
constexpr Rgb kMagenta = {0xFF, 0x00, 0xC0}, kTuneGreen = {0x00, 0xFF, 0x00};

}  // namespace

int main() {
    init(kSr);
    Panel p = Base();

    // Power-on with the left switch in the middle: FM depth's edit mode.
    Run r = Play(p, 50.0f);
    Check(Off(r.leds.left) && !Off(r.leds.right) && r.leds.right.b > r.leds.right.r,
          "left switch middle: FM depth, left LED dark, right LED blue");

    // Drone until the first gate.
    p.swl = 2;
    r = Play(p, 1000.0f);
    Check(r.finite && r.rms > 0.01f && r.peak <= 1.0f, "no gate yet: CSAW drones, within full scale");
    Check(Same(r.leds.left, kWhite), "left LED: the bank, ANALOG's white");
    Check(Same(r.leds.right, kOrange), "right LED: the model, the first one's orange");

    // The first gate hands the VCA to the envelope; after it, silence.
    p.gate = true;
    r = Play(p, 200.0f);
    Check(r.rms > 0.01f, "a gate: the note sounds");
    p.gate = false;
    Play(p, 2000.0f);
    r = Play(p, 200.0f);
    Check(r.rms < 1.0e-4f, "after the gate and its decay: silent");

    // Mute, then unmute: the drone comes back until the next gate.
    p.press = true;
    Play(p, 50.0f);
    r = Play(p, 200.0f);
    Check(r.rms < 1.0e-4f && Off(r.leds.left) && Off(r.leds.right), "a press mutes, and both LEDs go dark");
    p.press = true;
    Play(p, 50.0f);
    r = Play(p, 500.0f);
    Check(r.rms > 0.01f && Same(r.leds.left, kWhite) && Same(r.leds.right, kOrange),
          "a second press unmutes: drone again, no gate needed, both LEDs back");

    // The halves: one model a click through Joy's banks, wrapping; a flip goes back
    // to where that half was left.
    p.detents = 7;
    r = Play(p, 100.0f);
    Check(Same(r.leds.left, kYellow) && Same(r.leds.right, kYellow),
          "top half, 7 clicks on: SYNC+3X's yellow, its second model's yellow (SAW SYNC)");
    p.detents = -8;
    r = Play(p, 100.0f);
    Check(Same(r.leds.left, kRed) && Same(r.leds.right, kRed),
          "8 back, past the start: FLT+VOX's red, its seventh model's red (VOWEL FOF)");
    p.swl = 0;
    r = Play(p, 100.0f);
    Check(Same(r.leds.left, kGreen) && Same(r.leds.right, kOrange),
          "flip down: PHYSIC's green, its first model (PLUCKED)");
    p.detents = -1;
    r = Play(p, 100.0f);
    Check(Same(r.leds.left, kViolet) && Same(r.leds.right, kRed),
          "one click back from the start: NOISE's violet, its seventh model (TOY)");
    p.swl = 2;
    r = Play(p, 100.0f);
    Check(Same(r.leds.left, kRed) && Same(r.leds.right, kRed),
          "flip up: back to the top half where it was left");

    // FM depth, with the left switch in the middle: none at power-on, the left LED
    // dark, the right brighter as the depth goes up.
    p.swl = 1;
    r = Play(p, 50.0f);
    const int before = r.leds.right.b;
    p.detents = -10;
    r = Play(p, 100.0f);
    Check(r.leds.right.b == before, "FM depth starts at none: ten clicks down change nothing");
    p.detents = 10;
    r = Play(p, 100.0f);
    Check(Off(r.leds.left) && r.leds.right.b > before, "FM depth up ten clicks: the right LED brighter");
    p.detents = -10;
    Play(p, 50.0f);
    p.swl = 2;
    r = Play(p, 100.0f);
    Check(Same(r.leds.right, kRed), "FM depth left the model alone");

    // TUNE, right switch up.
    p.swr = 2;
    r = Play(p, 50.0f);
    Check(Same(r.leds.right, kTuneGreen) && Off(r.leds.left), "TUNE at true pitch: green, left LED dark");
    p.detents = 10;
    r = Play(p, 50.0f);
    Check(!Same(r.leds.right, kTuneGreen) && r.leds.right.r > 0, "TUNE ten clicks up: amber");
    p.press = true;
    r = Play(p, 50.0f);
    Check(Same(r.leds.right, kTuneGreen), "a press: back to true pitch");
    p.detents = 500;
    r = Play(p, 50.0f);
    Check(r.leds.right.r == 0xFF, "TUNE stops at a whole tone: full brightness");
    p.press = true;
    Play(p, 50.0f);

    // The envelope menu, right switch down: ATTACK, a press, DECAY.
    p.swr = 0;
    r = Play(p, 50.0f);
    Check(r.leds.right.r > 0 && r.leds.right.b == 0 && Off(r.leds.left), "envelope menu: ATTACK, amber, left LED dark");
    p.press = true;
    r = Play(p, 50.0f);
    Check(r.leds.right.b > 0 && r.leds.right.r == 0, "a press: DECAY, blue");
    p.press = true;
    Play(p, 50.0f);

    // Pitch, on FOLD with no fold, a sine: 0 V is C3, a volt an octave, TUNE's
    // whole tone, and FM up and down. The drone again first, by mute and unmute.
    p.swr = 1;
    p.press = true; Play(p, 20.0f);
    p.press = true; Play(p, 20.0f);
    p.detents = 3 - 26; Play(p, 20.0f);   // from VOWEL FOF to FOLD
    p.k1 = 0.0f; p.k2 = 0.0f;
    r = Play(p, 50.0f);
    Check(Same(r.leds.left, kWhite) && Same(r.leds.right, kMagenta), "ANALOG's fourth model, FOLD");
    const float c3 = 130.8128f;
    r = Play(p, 1000.0f);
    Check(std::fabs(Cents(r.hz, c3)) < 15.0f, "0 V: C3");
    std::printf("      0 V: %.2f Hz, %+.1f cents from C3 (zero crossings over a second)\n", r.hz, Cents(r.hz, c3));
    const float hz0 = r.hz;
    p.voct = 1.0f;
    r = Play(p, 1000.0f);
    Check(std::fabs(Cents(r.hz, 2.0f * hz0) ) < 15.0f, "+1 V: an octave up");
    p.voct = 0.0f;
    p.swr = 2; p.detents = 500; Play(p, 20.0f);
    p.swr = 1;
    r = Play(p, 1000.0f);
    Check(std::fabs(Cents(r.hz, hz0) - 200.0f) < 15.0f, "TUNE at its top: a whole tone up");
    p.swr = 2; p.press = true; Play(p, 20.0f);
    p.swr = 1;
    p.fm = 0.2f;
    r = Play(p, 1000.0f);
    Check(std::fabs(Cents(r.hz, hz0)) < 15.0f, "FM in, depth at none: no FM");
    p.swl = 1; p.detents = 64; Play(p, 20.0f);
    p.swl = 2;
    r = Play(p, 1000.0f);
    Check(std::fabs(Cents(r.hz, hz0) - 600.0f) < 20.0f, "FM +0.2 of full scale at full depth: six semitones up");
    p.fm = -0.2f;
    r = Play(p, 1000.0f);
    Check(std::fabs(Cents(r.hz, hz0) + 600.0f) < 20.0f, "FM -0.2: six semitones down");
    p.swl = 1; p.detents = -64; Play(p, 20.0f);
    p.swl = 2;
    r = Play(p, 1000.0f);
    Check(std::fabs(Cents(r.hz, hz0)) < 15.0f, "FM depth back to none: no FM");
    p.fm = 0.0f;

    // All 48 models: each its own pair of LEDs, and finite across its knobs and the
    // V/OCT range, struck by a gate at every corner (the percussive ones need it).
    const float knobs[] = {0.0f, 0.5f, 1.0f};
    const float volts[] = {-2.0f, 0.0f, 3.0f, 5.0f};
    bool allFinite = true, allInRange = true;
    int quiet = 0, corners = 0;
    Leds seen[48];
    int distinct = 0;
    for (int half = 0; half < 2; half++) {
        p.swl = half == 0 ? 2 : 0;
        Play(p, 20.0f);
        const int count = half == 0 ? 27 : 21;
        for (int m = 0; m < count; m++) {
            r = Play(p, 5.0f);
            bool fresh = true;
            for (int i = 0; i < distinct; i++)
                if (Same(seen[i].left, r.leds.left) && Same(seen[i].right, r.leds.right)) fresh = false;
            if (fresh && distinct < 48) seen[distinct++] = r.leds;
            for (float k1 : knobs)
                for (float k2 : knobs)
                    for (float v : volts) {
                        p.k1 = k1; p.k2 = k2; p.voct = v;
                        p.gate = false; Play(p, 2.0f);
                        p.gate = true;
                        r = Play(p, 150.0f);
                        corners++;
                        if (!r.finite) allFinite = false;
                        if (r.peak > 1.0f) allInRange = false;
                        if (!(r.rms > 1.0e-4f)) quiet++;
                    }
            p.gate = false;
            p.detents = 1;
            Play(p, 5.0f);
        }
    }
    Check(distinct == 48, "48 models, 48 different pairs of LEDs");
    Check(allFinite, "all 48 models finite at every corner tried (TIMBRE and COLOR 0/0.5/1, -2 to +5 V)");
    Check(allInRange, "and never past full scale");
    std::printf("      %d of %d corners near silent\n", quiet, corners);

    std::printf("\n%s: %d failed\n", fails ? "FAIL" : "PASS", fails);
    return fails ? 1 : 0;
}
