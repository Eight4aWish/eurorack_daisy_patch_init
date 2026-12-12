#pragma once
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 David Baghurst
//
// chaos_core::TuneKnob -- the TUNE pot's law: three octaves, and a note when it stops.
//
// The pot spans A1 to A4 (55-440 Hz), exponential, so its travel is 36 semitones.
// While it is being turned the pitch follows it, smoothly. When it has been still
// for kRestMs the pitch glides onto the nearest semitone (A = 440 Hz, equal
// temperament) and stays there until the pot is turned again: a sweep is a sweep,
// and where it ends is a note. V/OCT is added by the host afterwards, unquantised.
//
// Why (David, 2026-12-12): tuning by the knob was hard. Until then TUNE ran five
// octaves, 27.5-880 Hz, with no fine control: about 5 degrees of turn to a semitone,
// and on the Teensy's 10-bit pot a count was 6 cents. Three octaves is about 8
// degrees to a semitone, which makes it easy to stop in the semitone meant; the
// settle does the rest. The octaves above and below are V/OCT's.
//
// Platform-free, like the rest of chaos_core: the host passes the pot as 0..1 and
// the time since the last call. One call per control tick, from the control loop.

#include <math.h>

namespace chaos_core {

    class TuneKnob {
    public:
        static constexpr float kLowHz     = 55.0f;    // A1, the pot fully down
        static constexpr float kSemitones = 36.0f;    // three octaves: A4, 440 Hz, fully up
        // Travel that counts as a turn, in semitones. About 2 degrees of the pot, and
        // 7 counts of the Teensy's 1023: above the noise of a pot at rest, below
        // anything a hand does on purpose.
        static constexpr float kMoveSemis = 0.25f;
        // Still for this long means stopped. A turn slower than kMoveSemis in this
        // time (a full sweep taking more than about 36 s) settles on the way, in steps.
        static constexpr float kRestMs    = 250.0f;
        // Time constant of the pitch's move to where it is going: onto the note at a
        // stop, back to the pot at the start of a turn. No jump either way.
        static constexpr float kGlideMs   = 30.0f;

        // One control tick: the pot, 0..1, and the milliseconds since the last call.
        // Returns the pitch in Hz, before V/OCT.
        float update(float norm, float dtMs) {
            if (!(norm > 0.0f)) norm = 0.0f; else if (norm > 1.0f) norm = 1.0f;   // NaN -> 0
            if (!(dtMs > 0.0f)) dtMs = 0.0f; else if (dtMs > 100.0f) dtMs = 100.0f;
            const float s = norm * kSemitones;

            if (!started_) {                    // power-on: on the note nearest the pot
                started_ = true; settled_ = true;
                anchor_ = s; note_ = roundf(s); out_ = note_;
            } else if (fabsf(s - anchor_) > kMoveSemis) {
                settled_ = false; anchor_ = s; restMs_ = 0.0f;     // turning
            } else if (!settled_) {
                restMs_ += dtMs;
                if (restMs_ >= kRestMs) { settled_ = true; anchor_ = s; note_ = roundf(s); }
            }

            const float target = settled_ ? note_ : s;
            out_ += (target - out_) * (dtMs / (kGlideMs + dtMs));
            return kLowHz * exp2f(out_ / 12.0f);
        }

        // On a note (true), or following the pot (false).
        bool  settled() const { return settled_; }
        // Where the pitch is, in semitones above kLowHz. For a display, or a test.
        float semitones() const { return out_; }

    private:
        bool  started_ = false, settled_ = true;
        float anchor_ = 0.0f;    // the pot when it last moved, or when it settled
        float note_ = 0.0f, out_ = 0.0f, restMs_ = 0.0f;
    };

}  // namespace chaos_core
