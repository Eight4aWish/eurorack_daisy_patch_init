#pragma once
// Candidates in reserve: measured, tabled and passing tametest, but not chosen
// (docs/SECRET.md, section 3). These three were auditioned for the second twelve
// on 2026-12-08 and left out by ear. Host tools only: the firmware builds
// src/Registry.cpp and nothing here, so a candidate never changes what Secret
// plays until it is promoted.
//
// Equations checked against Sprott's own page (the |x| jerk), Wikipedia
// (Rabinovich-Fabrikant) and dynamicmath.xyz (Halvorsen).
//
// A second knob has to be a real parameter. Rescaling x, y, z and time absorbs
// four coefficients, so a five-term flow has one parameter and a six-term flow
// two; a knob on an absorbed coefficient changes level and speed and nothing
// else. Measured that way and dropped or changed: Sprott D (five terms, one
// parameter), Sprott O (two, but its chaos is a sliver on the edge of escape)
// and Halvorsen's coupling.

#include <math.h>
#include "chaos_core/OdeModel.h"

namespace chaos_core {

    // ─── Sprott's |x| jerk ────────────────────────────────────────────────────
    // x''' = -A x'' - B x' + |x| - 1  (Sprott 2000; A 0.6, B 1 chaotic, with a
    // period-doubling route as A falls from 0.8 to 0.5). The simplest chaotic
    // circuit's equation: one fold, |x|, and nothing else nonlinear.
    // CHAOS = A (reversed: less damping is more chaotic), CHAR = B.
    class CandSprottJerk : public OdeModel<3, CandSprottJerk> {
    public:
        CandSprottJerk() {
            name = "SPROTT JERK"; chaosLabel = "A"; charLabel = "B";
            chaosMin = 0.80f; chaosMax = 0.56f;   // measured: escapes below, sooner at low B
            charMin  = 1.0f;  charMax  = 1.12f;
            dtBase = 0.05f;  divergeBound = 50.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 64.0f * kRefSampleRate;  // P class
            modScale = 0.03f; modMin = chaosMin; modMax = chaosMax;
            gainL = 0.872f; gainR = 0.907f;   // measured, characterise
            xMin = -2.2f; xRange = 4.5f; yMin = -1.9f; yRange = 3.9f;
            cvScaleX = 2.2f; cvScaleY = 2.5f;
            pitchClass = PITCH_COHERENT;   // free clarity 0.80-0.82
            tameGain = 0.1f;   // TAME through x: clarity 0.81 -> 1.00, control 1%
        }
        void initState(float* s) const { s[0] = 0.0f; s[1] = 0.0f; s[2] = 0.0f; }
        void deriv(const float* s, float drive, float* ds) const {
            ds[0] = s[1] + drive;
            ds[1] = s[2];
            ds[2] = -chaos_ * s[2] - char_ * s[1] + fabsf(s[0]) - 1.0f;
        }
        bool escaped() const { return anyDiverged(3); }
        float getX() const override { return s_[0] + 0.5f; }
        float getY() const override { return s_[1] - 0.3f; }
    };

    // ─── Halvorsen ────────────────────────────────────────────────────────────
    // dx = -a x - 4 y - c z - y^2, and cyclically for y and z. Three-fold
    // symmetric; a 1.27-1.89 in the galleries, with c = 4. With one coupling for
    // both neighbours, a second knob on it only rescales time and level (measured:
    // the map depends on a / b alone), so c splits the two: the coupling to the
    // next variable stays 4, to the one after it is c.
    // CHAOS = a (reversed: less damping is more chaotic), CHAR = c.
    class CandHalvorsen : public OdeModel<3, CandHalvorsen> {
    public:
        CandHalvorsen() {
            name = "HALVORSEN"; chaosLabel = "a"; charLabel = "c";
            chaosMin = 2.4f;  chaosMax = 1.35f;   // measured: escapes below, sooner at low c
            charMin  = 3.2f;  charMax  = 5.6f;
            dtBase = 0.01f;  divergeBound = 200.0f;
            simRateMin = 50.0f; simRateMax = 2000.0f;
            maxStepsPerSecond = 64.0f * kRefSampleRate;  // P class
            modScale = 0.15f; modMin = chaosMin; modMax = chaosMax;
            gainL = 0.147f; gainR = 0.147f;   // measured, characterise
            xMin = -11.5f; xRange = 22.9f; yMin = -11.5f; yRange = 22.9f;
            cvScaleX = 0.43f; cvScaleY = 0.43f;
            pitchClass = PITCH_INCOHERENT;   // free clarity 0.59-0.60
            tameGain = 1.0f;   // TAME through x: clarity 0.60 -> 1.00, control 20%
        }
        void initState(float* s) const { s[0] = -5.0f; s[1] = 0.0f; s[2] = 0.0f; }
        void deriv(const float* s, float drive, float* ds) const {
            ds[0] = -chaos_ * s[0] - 4.0f * s[1] - char_ * s[2] - s[1] * s[1] + drive;
            ds[1] = -chaos_ * s[1] - 4.0f * s[2] - char_ * s[0] - s[2] * s[2];
            ds[2] = -chaos_ * s[2] - 4.0f * s[0] - char_ * s[1] - s[0] * s[0];
        }
        bool escaped() const { return anyDiverged(3); }
        float getX() const override { return s_[0] + 3.8f; }
        float getY() const override { return s_[1] + 3.8f; }
    };

    // ─── Rabinovich–Fabrikant ─────────────────────────────────────────────────
    // dx = y (z - 1 + x^2) + g x, dy = x (3 z + 1 - x^2) + g y, dz = -2 z (alpha + x y)
    // Chaotic at g 0.87, alpha 1.1; at g 0.1 chaotic at alpha 0.98 and a limit
    // cycle at 0.14. Known for what it does to integrators. CHAOS = g, CHAR = alpha.
    class CandRabinovichFabrikant : public OdeModel<3, CandRabinovichFabrikant> {
    public:
        CandRabinovichFabrikant() {
            name = "RABINOVICH FABRIKANT"; chaosLabel = "g"; charLabel = "a";
            // Measured: bounded only in a strip, alpha above ~1 and g below ~0.8,
            // with the chaos along its low-alpha edge and escape just past it. The
            // published point (g 0.87, alpha 1.1) escapes here, in single precision
            // at this step. The corner at high g and low alpha is kept as an edge
            // that stutters; where it starts moves with the step, so with pitch.
            chaosMin = 0.4f;  chaosMax = 0.78f;
            charMin  = 1.02f; charMax  = 1.2f;
            dtBase = 0.005f; divergeBound = 100.0f;
            simRateMin = 50.0f; simRateMax = 2000.0f;
            maxStepsPerSecond = 64.0f * kRefSampleRate;  // P class
            modScale = 0.1f;  modMin = chaosMin; modMax = chaosMax;
            gainL = 3.122f; gainR = 1.246f;   // measured, characterise
            xMin = -0.8f; xRange = 1.6f; yMin = -1.6f; yRange = 3.1f;
            cvScaleX = 6.3f; cvScaleY = 3.2f;
            pitchClass = PITCH_COHERENT;   // free clarity 0.72-0.74
            tameGain = 0.3f; tameVar = 1;   // TAME through y: clarity 0.73 -> 1.00, control 13%
        }
        void initState(float* s) const { s[0] = -1.0f; s[1] = 0.0f; s[2] = 0.5f; }
        void deriv(const float* s, float drive, float* ds) const {
            const float x2 = s[0] * s[0];
            ds[0] = s[1] * (s[2] - 1.0f + x2) + chaos_ * s[0] + drive;
            ds[1] = s[0] * (3.0f * s[2] + 1.0f - x2) + chaos_ * s[1];
            ds[2] = -2.0f * s[2] * (char_ + s[0] * s[1]);
        }
        bool escaped() const { return anyDiverged(3); }
        float getX() const override { return s_[0] + 1.1f; }
        float getY() const override { return s_[1] - 1.07f; }
    };

    // Defined in src/Candidates.cpp, which only host tools build.
    constexpr int N_CANDIDATES = 3;
    extern ChaosBase* candidates[N_CANDIDATES];

}  // namespace chaos_core
