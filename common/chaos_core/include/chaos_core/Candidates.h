#pragma once
// Candidates in reserve for a later bank: measured, tabled and passing tametest,
// but not chosen for bank 2 (docs/SECRET.md, section 3). Host tools only: the
// firmware builds src/Registry.cpp and nothing here, so a candidate never changes
// what Secret plays until it is promoted into a bank.

#include <math.h>
#include "chaos_core/OdeModel.h"

namespace chaos_core {

    // ─── Rikitake two-disc dynamo ─────────────────────────────────────────────
    // A model of the geomagnetic field's polarity reversals (Rikitake 1958):
    //   dx = -mu x + y z,  dy = -mu y + (z - a) x,  dz = 1 - x y
    // x and y flip sign together at irregular intervals: under the pitch, a
    // rhythm. Chaotic at mu = 2, a = 5. CHAOS = mu (reversed), CHAR = a.
    //
    // Replaces the hyperchaotic Rössler, which was measured unplayable: in
    // Rössler's 1979 form it stays bounded only at isolated points near
    // a = 0.25, d = 0.05 (3 of 117 on a fine grid), swinging to ~170 even there,
    // and escapes to infinity everywhere else.
    class CandRikitake : public OdeModel<3, CandRikitake> {
    public:
        CandRikitake() {
            name = "RIKITAKE"; chaosLabel = "m"; charLabel = "a";
            // Reversed, so CHAOS up is more chaotic as on every other model:
            // measured, mu above ~2.6 is a period-3 band and below ~2.2 chaos.
            chaosMin = 2.9f;  chaosMax = 1.0f;
            charMin  = 3.0f;  charMax  = 7.0f;
            dtBase = 0.02f;  divergeBound = 200.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 64.0f * kRefSampleRate;  // P class
            modScale = 0.2f;  modMin = chaosMin; modMax = chaosMax;
            gainL = 0.247f; gainR = 0.492f;   // measured, characterise
            xMin = -8.7f; xRange = 17.8f; yMin = -5.2f; yRange = 10.2f;
            cvScaleX = 0.5f; cvScaleY = 0.9f;
            pitchClass = PITCH_INCOHERENT;   // reversals, as Lorenz's lobes
        }
        void initState(float* s) const { s[0] = 1.0f; s[1] = 0.5f; s[2] = 0.5f; }
        void deriv(const float* s, float drive, float* ds) const {
            ds[0] = -chaos_ * s[0] + s[1] * s[2] + drive;
            ds[1] = -chaos_ * s[1] + (s[2] - char_) * s[0];
            ds[2] = 1.0f - s[0] * s[1];
        }
        bool escaped() const { return anyDiverged(3); }
        float getX() const override { return s_[0]; }
        float getY() const override { return s_[1]; }
    };

    // ─── Shimizu–Morioka ──────────────────────────────────────────────────────
    // dx = y, dy = (1 - z) x - lambda y, dz = -alpha z + x^2
    // Lorenz-like lobe switching, slower. Chaotic near lambda 0.75-0.81,
    // alpha 0.375-0.45. CHAOS = lambda, CHAR = alpha.
    class CandShimizuMorioka : public OdeModel<3, CandShimizuMorioka> {
    public:
        CandShimizuMorioka() {
            name = "SHIMIZU MORIOKA"; chaosLabel = "l"; charLabel = "a";
            chaosMin = 0.4f;  chaosMax = 0.95f;   // measured: period-1, 2, 4 cascade below ~0.6
            charMin  = 0.3f;  charMax  = 0.5f;
            dtBase = 0.05f;  divergeBound = 100.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 64.0f * kRefSampleRate;  // P class
            modScale = 0.05f; modMin = chaosMin; modMax = chaosMax;
            gainL = 1.141f; gainR = 1.233f;   // measured, characterise
            xMin = -1.5f; xRange = 3.0f; yMin = -1.0f; yRange = 2.7f;
            cvScaleX = 3.0f; cvScaleY = 2.8f;
            pitchClass = PITCH_INCOHERENT;
        }
        void initState(float* s) const { s[0] = 0.1f; s[1] = 0.0f; s[2] = 0.0f; }
        void deriv(const float* s, float drive, float* ds) const {
            ds[0] = s[1] + drive;
            ds[1] = (1.0f - s[2]) * s[0] - chaos_ * s[1];
            ds[2] = -char_ * s[2] + s[0] * s[0];
        }
        bool escaped() const { return anyDiverged(3); }
        float getX() const override { return s_[0]; }
        float getY() const override { return s_[2] - 1.0f; }   // centred, roughly
    };

    // ─── Genesio–Tesi ─────────────────────────────────────────────────────────
    // Jerk system: x''' = -a x'' - b x' - c x + x^2
    // dx = y, dy = z, dz = -c x - b y - a z + x^2.  Chaotic at a 0.44, b 1.1, c 1.
    // Escapes to infinity just outside its chaotic band. CHAOS = a, CHAR = b.
    class CandGenesioTesi : public OdeModel<3, CandGenesioTesi> {
    public:
        CandGenesioTesi() {
            name = "GENESIO TESI"; chaosLabel = "a"; charLabel = "b";
            // Measured: escapes to infinity in the corner a < ~0.48 with b < ~1.05,
            // right against the chaotic band. Trimmed to a sliver, kept as an edge
            // that stutters (re-seeds), as Chua's corner is.
            chaosMin = 0.42f; chaosMax = 0.55f;
            charMin  = 1.04f; charMax  = 1.2f;
            dtBase = 0.05f;  divergeBound = 50.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 64.0f * kRefSampleRate;  // P class
            modScale = 0.02f; modMin = chaosMin; modMax = chaosMax;
            gainL = 1.511f; gainR = 1.870f;   // measured, characterise
            xMin = -0.6f; xRange = 1.9f; yMin = -0.7f; yRange = 1.7f;
            cvScaleX = 3.5f; cvScaleY = 4.5f;
            pitchClass = PITCH_COHERENT;
        }
        void initState(float* s) const { s[0] = 0.1f; s[1] = 0.0f; s[2] = 0.0f; }
        void deriv(const float* s, float drive, float* ds) const {
            ds[0] = s[1] + drive;
            ds[1] = s[2];
            ds[2] = -kC * s[0] - char_ * s[1] - chaos_ * s[2] + s[0] * s[0];
        }
        bool escaped() const { return anyDiverged(3); }
        float getX() const override { return s_[0]; }
        float getY() const override { return s_[1]; }
    private:
        static constexpr float kC = 1.0f;
    };

    // ═══ Candidates for the second twelve (2026-12-08) ═══════════════════════
    // Secret's next firmware puts twelve models on B1 and twelve on B2: B1 the
    // ones that hold a pitch (coherent and forced), B2 the wild ones (lobe
    // switching, bursting). Nine slots are open, three on B1 and six on B2;
    // these twelve are auditioned for them (docs/SECRET.md, section 3).
    // Equations checked against Sprott's own pages (the nineteen flows, the
    // |x| jerk), Wikipedia (Thomas, Rabinovich-Fabrikant) and dynamicmath.xyz
    // (Halvorsen, Dadras, Aizawa). Arneodo and Ueda are from memory of the
    // literature and checked only by their behaviour here.
    //
    // A second knob has to be a real parameter. Rescaling x, y, z and time
    // absorbs four coefficients, so a five-term flow has one parameter and a
    // six-term flow two; a knob on an absorbed coefficient changes level and
    // speed and nothing else. Measured that way and dropped or changed: Sprott D
    // (five terms, one parameter), Sprott O (two, but its chaos is a sliver on
    // the edge of escape), Halvorsen's coupling and Sprott G's first CHAR.

    // ─── Arneodo–Coullet–Tresser ──────────────────────────────────────────────
    // Jerk system: x''' = -x'' - b x' + a x - x^3.  Chaotic at a 5.5, b 3.5.
    // Two mirror-image spirals (x -> -x) that merge into one double scroll.
    // CHAOS = a, CHAR = b.
    class CandArneodo : public OdeModel<3, CandArneodo> {
    public:
        CandArneodo() {
            name = "ARNEODO"; chaosLabel = "a"; charLabel = "b";
            chaosMin = 3.0f;  chaosMax = 5.4f;   // measured: escapes above, sooner at low b
            charMin  = 3.3f;  charMax  = 4.5f;
            dtBase = 0.02f;  divergeBound = 100.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 64.0f * kRefSampleRate;  // P class
            modScale = 0.4f;  modMin = chaosMin; modMax = chaosMax;
            gainL = 0.514f; gainR = 0.457f;   // measured, characterise
            xMin = -3.9f; xRange = 7.8f; yMin = -6.8f; yRange = 13.6f;
            cvScaleX = 1.3f; cvScaleY = 0.73f;
            pitchClass = PITCH_INCOHERENT;   // the double scroll switches lobes: free clarity 0.14-0.19
            // tameGain 0: feedback cleaned it only by forcing (clarity 1.00 at 142% control
            // through x, 0.7 at 67%). TAME leaves it free.
        }
        void initState(float* s) const { s[0] = 0.1f; s[1] = 0.0f; s[2] = 0.0f; }
        void deriv(const float* s, float drive, float* ds) const {
            ds[0] = s[1] + drive;
            ds[1] = s[2];
            ds[2] = chaos_ * s[0] - char_ * s[1] - s[2] - s[0] * s[0] * s[0];
        }
        bool escaped() const { return anyDiverged(3); }
        float getX() const override { return s_[0]; }
        float getY() const override { return s_[1]; }
    };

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

    // ─── Ueda ─────────────────────────────────────────────────────────────────
    // x'' + k x' + x^3 = B cos(phi), phi' = 1: Duffing with no linear spring.
    // Ueda's "randomly transitional" attractor is at k 0.05, B 7.5. Forced, so
    // its pitch is the drive's. CHAOS = B, CHAR = k (damping).
    class CandUeda : public OdeModel<3, CandUeda> {
    public:
        CandUeda() {
            name = "UEDA"; chaosLabel = "B"; charLabel = "k";
            chaosMin = 2.0f;  chaosMax = 13.0f;
            charMin  = 0.02f; charMax  = 0.3f;
            dtBase = 0.05f;  divergeBound = 100.0f;
            simRateMin = 100.0f; simRateMax = 10000.0f;
            maxStepsPerSecond = 64.0f * kRefSampleRate;
            modScale = 1.0f;  modMin = chaosMin; modMax = chaosMax;
            gainL = 0.466f; gainR = 0.284f;   // measured, characterise
            xMin = -4.1f; xRange = 8.2f; yMin = -8.5f; yRange = 17.0f;
            cvScaleX = 1.2f; cvScaleY = 0.58f;
            pitchClass = PITCH_FORCED;   // pitch is the drive's; free clarity 0.69-0.71
            tameGain = 0.1f;   // TAME through x: clarity 0.70 -> 1.00, control under 1%
        }
        float naturalFreq(float, float) const override { return 0.15915494f; }   // the drive, 1/2pi
        void initState(float* s) const { s[0] = 0.1f; s[1] = 0.0f; s[2] = 0.0f; }
        void deriv(const float* s, float drive, float* ds) const {
            ds[0] = s[1] + drive;
            ds[1] = -char_ * s[1] - s[0] * s[0] * s[0] + chaos_ * cosf(s[2]);
            ds[2] = 1.0f;
        }
        void wrap() { if (s_[2] > 6.28318531f) s_[2] -= 6.28318531f; }
        bool escaped() const { return diverged(s_[0]) || diverged(s_[1]) || nonFinite(s_[2]); }
        float getX() const override { return s_[0]; }
        float getY() const override { return s_[1]; }
    };

    // ─── Sprott K ─────────────────────────────────────────────────────────────
    // dx = x y - z, dy = x - b y, dz = x + a z  (Sprott 1994, case K: a 0.3, b 1)
    // CHAOS = a, CHAR = b.
    class CandSprottK : public OdeModel<3, CandSprottK> {
    public:
        CandSprottK() {
            name = "SPROTT K"; chaosLabel = "a"; charLabel = "b";
            chaosMin = 0.18f; chaosMax = 0.38f;   // measured: escapes above ~0.39
            charMin  = 0.6f;  charMax  = 1.3f;
            dtBase = 0.05f;  divergeBound = 100.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 64.0f * kRefSampleRate;  // P class
            modScale = 0.05f; modMin = chaosMin; modMax = chaosMax;
            gainL = 0.445f; gainR = 0.395f;   // measured, characterise
            xMin = -4.4f; xRange = 8.8f; yMin = -4.2f; yRange = 8.4f;
            cvScaleX = 1.1f; cvScaleY = 1.2f;
            pitchClass = PITCH_COHERENT;   // free clarity 0.86-0.87
            tameGain = 0.1f; tameVar = 2;   // TAME through z: clarity 0.87 -> 1.00, control 1%
        }
        void initState(float* s) const { s[0] = 0.05f; s[1] = 0.05f; s[2] = 0.05f; }
        void deriv(const float* s, float drive, float* ds) const {
            ds[0] = s[0] * s[1] - s[2] + drive;
            ds[1] = s[0] - char_ * s[1];
            ds[2] = s[0] + chaos_ * s[2];
        }
        bool escaped() const { return anyDiverged(3); }
        float getX() const override { return s_[0] + 1.9f; }
        float getY() const override { return s_[2] - 3.0f; }
    };

    // ─── Sprott G ─────────────────────────────────────────────────────────────
    // dx = a x + z, dy = x z - b y, dz = -x + y  (Sprott 1994, case G: a 0.4, b 1)
    // CHAOS = a, CHAR = b.
    class CandSprottG : public OdeModel<3, CandSprottG> {
    public:
        CandSprottG() {
            name = "SPROTT G"; chaosLabel = "a"; charLabel = "b";
            chaosMin = 0.2f;  chaosMax = 0.43f;   // measured: escapes above ~0.45
            charMin  = 0.7f;  charMax  = 1.9f;
            dtBase = 0.05f;  divergeBound = 100.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 64.0f * kRefSampleRate;  // P class
            modScale = 0.05f; modMin = chaosMin; modMax = chaosMax;
            gainL = 0.581f; gainR = 0.588f;   // measured, characterise
            xMin = -3.5f; xRange = 7.0f; yMin = -3.6f; yRange = 7.3f;
            cvScaleX = 1.4f; cvScaleY = 1.4f;
            pitchClass = PITCH_INCOHERENT;   // free clarity 0.29-0.30
            tameGain = 0.3f;   // TAME through x: clarity 0.30 -> 1.00, control 6%
        }
        void initState(float* s) const { s[0] = 0.05f; s[1] = 0.05f; s[2] = 0.05f; }
        void deriv(const float* s, float drive, float* ds) const {
            ds[0] = chaos_ * s[0] + s[2] + drive;
            ds[1] = s[0] * s[2] - char_ * s[1];
            ds[2] = -s[0] + s[1];
        }
        bool escaped() const { return anyDiverged(3); }
        float getX() const override { return s_[0] + 1.1f; }
        float getY() const override { return s_[2] + 0.4f; }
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

    // ─── Thomas ───────────────────────────────────────────────────────────────
    // dx = sin y - b x, dy = sin z - b y, dz = sin x - c b z  (Thomas 1999, with
    // c = 1). b is the only parameter: a limit cycle below 0.329, chaos from
    // 0.208, and towards 0 a walk through a lattice of cells. c is added here,
    // z's damping against the others', to break the symmetry.
    // CHAOS = b (reversed), CHAR = c.
    class CandThomas : public OdeModel<3, CandThomas> {
    public:
        CandThomas() {
            name = "THOMAS"; chaosLabel = "b"; charLabel = "c";
            chaosMin = 0.28f; chaosMax = 0.08f;   // measured: a fixed point (silence) above 0.29 at high c
            charMin  = 0.5f;  charMax  = 1.4f;
            dtBase = 0.1f;   divergeBound = 200.0f;
            simRateMin = 100.0f; simRateMax = 10000.0f;
            maxStepsPerSecond = 64.0f * kRefSampleRate;  // T class: three sines
            modScale = 0.03f; modMin = chaosMin; modMax = chaosMax;
            gainL = 0.431f; gainR = 0.371f;   // measured, characterise
            xMin = -9.5f; xRange = 19.0f; yMin = -9.4f; yRange = 18.8f;
            cvScaleX = 0.52f; cvScaleY = 0.53f;
            pitchClass = PITCH_INCOHERENT;   // free clarity 0.79-0.80 at b 0.19, less as b falls
            // tameGain 0: nothing below 120% control found an orbit. TAME leaves it free.
        }
        void initState(float* s) const { s[0] = 0.1f; s[1] = 0.0f; s[2] = 0.0f; }
        void deriv(const float* s, float drive, float* ds) const {
            ds[0] = sinf(s[1]) - chaos_ * s[0] + drive;
            ds[1] = sinf(s[2]) - chaos_ * s[1];
            ds[2] = sinf(s[0]) - char_ * chaos_ * s[2];
        }
        bool escaped() const { return anyDiverged(3); }
        float getX() const override { return s_[0]; }
        float getY() const override { return s_[1]; }
    };

    // ─── Dadras ───────────────────────────────────────────────────────────────
    // dx = y - a x + b y z, dy = c y - x z + z, dz = d x y - e z
    // (Dadras & Momeni 2009: a 3, b 2.7, c 1.7, d 2, e 9). CHAOS = c, CHAR = a.
    class CandDadras : public OdeModel<3, CandDadras> {
    public:
        CandDadras() {
            name = "DADRAS"; chaosLabel = "c"; charLabel = "a";
            chaosMin = 1.2f;  chaosMax = 2.8f;   // measured: a fixed point (silence) below ~1.15, chaos from ~1.6
            charMin  = 1.5f;  charMax  = 5.0f;
            dtBase = 0.005f; divergeBound = 500.0f;
            simRateMin = 50.0f; simRateMax = 2000.0f;
            maxStepsPerSecond = 64.0f * kRefSampleRate;  // P class
            modScale = 0.2f;  modMin = chaosMin; modMax = chaosMax;
            gainL = 0.071f; gainR = 0.120f;   // measured, characterise
            xMin = -29.7f; xRange = 66.3f; yMin = -20.9f; yRange = 40.3f;
            cvScaleX = 0.13f; cvScaleY = 0.24f;
            pitchClass = PITCH_INCOHERENT;   // free clarity 0.14-0.19
            tameGain = 0.1f; tameVar = 1;   // TAME through y: clarity 0.17 -> 1.00 at c 1.7, a 3 (control 17%); 0.15 -> 0.42 over the range
        }
        void initState(float* s) const { s[0] = 1.1f; s[1] = 2.1f; s[2] = -2.0f; }
        void deriv(const float* s, float drive, float* ds) const {
            ds[0] = s[1] - char_ * s[0] + kB * s[1] * s[2] + drive;
            ds[1] = chaos_ * s[1] - s[0] * s[2] + s[2];
            ds[2] = kD * s[0] * s[1] - kE * s[2];
        }
        bool escaped() const { return anyDiverged(3); }
        float getX() const override { return s_[0]; }
        float getY() const override { return s_[1]; }
    private:
        static constexpr float kB = 2.7f, kD = 2.0f, kE = 9.0f;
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

    // ─── Aizawa (Langford) ────────────────────────────────────────────────────
    // dx = (z - b) x - d y, dy = d x + (z - b) y,
    // dz = c + a z - z^3/3 - (x^2 + y^2)(1 + e z) + f z x^3
    // a 0.95, b 0.7, c 0.6, d 3.5, e 0.25, f 0.1: a sphere with a tube through
    // it. d is the spin about the axis. CHAOS = c, CHAR = d.
    class CandAizawa : public OdeModel<3, CandAizawa> {
    public:
        CandAizawa() {
            name = "AIZAWA"; chaosLabel = "c"; charLabel = "d";
            chaosMin = 0.48f; chaosMax = 1.0f;   // measured: a fixed point (silence) below 0.46
            charMin  = 1.0f;  charMax  = 6.0f;
            dtBase = 0.02f;  divergeBound = 50.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 64.0f * kRefSampleRate;  // P class
            modScale = 0.1f;  modMin = chaosMin; modMax = chaosMax;
            gainL = 0.950f; gainR = 1.350f;   // measured, characterise
            xMin = -1.8f; xRange = 3.6f; yMin = -1.4f; yRange = 2.7f;
            cvScaleX = 2.7f; cvScaleY = 3.7f;
            pitchClass = PITCH_COHERENT;   // a torus: free clarity 0.71-0.72
            tameGain = 0.1f;   // TAME through x: clarity 0.71 -> 1.00, control under 1%
        }
        void initState(float* s) const { s[0] = 0.1f; s[1] = 0.0f; s[2] = 0.0f; }
        void deriv(const float* s, float drive, float* ds) const {
            const float x = s[0], y = s[1], z = s[2];
            ds[0] = (z - kB) * x - char_ * y + drive;
            ds[1] = char_ * x + (z - kB) * y;
            ds[2] = chaos_ + kA * z - z * z * z * (1.0f / 3.0f)
                  - (x * x + y * y) * (1.0f + kE * z) + kF * z * x * x * x;
        }
        bool escaped() const { return anyDiverged(3); }
        float getX() const override { return s_[0]; }
        float getY() const override { return s_[2] - 0.67f; }
    private:
        static constexpr float kA = 0.95f, kB = 0.7f, kE = 0.25f, kF = 0.1f;
    };

    // ─── Sprott P ─────────────────────────────────────────────────────────────
    // dx = a y + z, dy = -x + y^2, dz = x + b y  (Sprott 1994, case P: a 2.7, b 1)
    // CHAOS = a, CHAR = b.
    class CandSprottP : public OdeModel<3, CandSprottP> {
    public:
        CandSprottP() {
            name = "SPROTT P"; chaosLabel = "a"; charLabel = "b";
            // Measured: period 1 at high a, a cascade into chaos as it falls, and
            // escape right behind the chaos, on a diagonal that rises with b.
            chaosMin = 3.0f;  chaosMax = 2.63f;
            charMin  = 0.82f; charMax  = 1.0f;
            dtBase = 0.05f;  divergeBound = 100.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 64.0f * kRefSampleRate;  // P class
            modScale = 0.25f; modMin = chaosMin; modMax = chaosMax;
            gainL = 1.222f; gainR = 2.237f;   // measured, characterise
            xMin = -1.4f; xRange = 2.9f; yMin = -1.1f; yRange = 2.1f;
            cvScaleX = 3.4f; cvScaleY = 4.7f;
            pitchClass = PITCH_INCOHERENT;   // free clarity 0.34-0.52
            tameGain = 0.3f;   // TAME through x: clarity 0.43 -> 1.00, control 26%
        }
        void initState(float* s) const { s[0] = 0.05f; s[1] = 0.05f; s[2] = 0.05f; }
        void deriv(const float* s, float drive, float* ds) const {
            ds[0] = chaos_ * s[1] + s[2] + drive;
            ds[1] = -s[0] + s[1] * s[1];
            ds[2] = s[0] + char_ * s[1];
        }
        bool escaped() const { return anyDiverged(3); }
        float getX() const override { return s_[0] - 0.7f; }
        float getY() const override { return s_[1] + 0.27f; }
    };

    // ─── Sprott H ─────────────────────────────────────────────────────────────
    // dx = -y + z^2, dy = x + a y, dz = x - b z  (Sprott 1994, case H: a 0.5, b 1)
    // CHAOS = a, CHAR = b.
    class CandSprottH : public OdeModel<3, CandSprottH> {
    public:
        CandSprottH() {
            name = "SPROTT H"; chaosLabel = "a"; charLabel = "b";
            chaosMin = 0.24f; chaosMax = 0.5f;   // measured: escapes above 0.5. Loud at the top of both knobs
            charMin  = 0.8f;  charMax  = 1.5f;
            dtBase = 0.02f;  divergeBound = 200.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 64.0f * kRefSampleRate;  // P class
            modScale = 0.06f; modMin = chaosMin; modMax = chaosMax;
            gainL = 0.366f; gainR = 0.704f;   // measured, characterise
            xMin = -6.2f; xRange = 12.4f; yMin = -3.1f; yRange = 6.2f;
            cvScaleX = 0.79f; cvScaleY = 1.6f;
            pitchClass = PITCH_INCOHERENT;   // free clarity 0.12-0.13
            // tameGain 0: through x the feedback throws it off its attractor (guard
            // re-seeds), through y and z it only forces. TAME leaves it free.
        }
        void initState(float* s) const { s[0] = 0.05f; s[1] = 0.05f; s[2] = 0.05f; }
        void deriv(const float* s, float drive, float* ds) const {
            ds[0] = -s[1] + s[2] * s[2] + drive;
            ds[1] = s[0] + chaos_ * s[1];
            ds[2] = s[0] - char_ * s[2];
        }
        bool escaped() const { return anyDiverged(3); }
        float getX() const override { return s_[0] + 2.5f; }
        float getY() const override { return s_[2] + 1.0f; }
    };

    // Defined in src/Candidates.cpp, which only host tools build.
    constexpr int N_CANDIDATES = 15;
    extern ChaosBase* candidates[N_CANDIDATES];

}  // namespace chaos_core
