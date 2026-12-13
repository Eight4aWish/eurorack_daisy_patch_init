#pragma once
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 David Baghurst
//
// chaos_core::TuneKnob -- the TUNE pot's law: a fine tune, a whole tone either way.
//
// At its centre the pot plays C3 (130.81 Hz) with 0 V on V/OCT. Its travel is two
// semitones down to two semitones up, even in cents, and it is not quantised. V/OCT
// is added by the host afterwards and does all the rest: the note, and the octave.
//
// Why (David, 2026-12-13): "the tuning knob needs to be fine tuning up and down say
// one whole note. If I want to move up or down further than that I would mess with
// the thing which is creating the 1v/oct pitch information." How far a model sits
// from the note asked for depends on the model, so each one wants trimming by ear,
// and a knob that spans octaves cannot do that. The three octaves with a semitone
// settle of 2026-12-12 put the knob on a note the model then missed: he heard 20 to
// 40 cents, a different amount on each model. Before that TUNE ran five octaves.
// On the Teensy's 10-bit pot a count is now 0.4 cents, where it was 6.
//
// Platform-free, like the rest of chaos_core: the host passes the pot as 0..1 and
// the time since the last call. One call per control tick, from the control loop.

#include <math.h>

namespace chaos_core {

    class TuneKnob {
    public:
        static constexpr float kCentreHz  = 130.8128f;   // C3: the pot at its centre, 0 V on V/OCT
        static constexpr float kSemitones = 2.0f;        // the pot's reach either side of the centre
        // Time constant of the pitch's move to the pot: enough to take the grain off
        // a 10-bit pot, too short to hear as a glide.
        static constexpr float kGlideMs   = 30.0f;

        // One control tick: the pot, 0..1, and the milliseconds since the last call.
        // Returns the pitch in Hz, before V/OCT.
        float update(float norm, float dtMs) {
            if (!(norm > 0.0f)) norm = 0.0f; else if (norm > 1.0f) norm = 1.0f;   // NaN -> 0
            if (!(dtMs > 0.0f)) dtMs = 0.0f; else if (dtMs > 100.0f) dtMs = 100.0f;
            const float s = (2.0f * norm - 1.0f) * kSemitones;
            if (!started_) { started_ = true; out_ = s; }      // power-on: where the pot is
            else out_ += (s - out_) * (dtMs / (kGlideMs + dtMs));
            return kCentreHz * exp2f(out_ / 12.0f);
        }

        // Where the pitch is, in semitones from the centre, -kSemitones..+kSemitones.
        // For a display, or a test.
        float semitones() const { return out_; }

        // The ends of the pot, in Hz, for a host's display.
        static float lowHz()  { return kCentreHz * exp2f(-kSemitones / 12.0f); }
        static float highHz() { return kCentreHz * exp2f( kSemitones / 12.0f); }

    private:
        bool  started_ = false;
        float out_ = 0.0f;
    };

}  // namespace chaos_core
