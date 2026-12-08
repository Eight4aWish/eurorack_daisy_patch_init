#pragma once
// The second twelve: the models added on 2026-12-08, chosen by ear from fifteen
// measured candidates (docs/SECRET.md, section 3). With them Secret has
// twenty-four, twelve on each of two buttons: the ones that hold a pitch on B1,
// the wild ones on B2 (Registry.h has the two lists). Each was characterised,
// mapped with periodmap, given pitch tables (PitchTablesSecondTwelve.h) and
// passed tametest before promotion. They share OdeModel's RK4 stepper;
// Attractors.h and Bank2.h hold the first twelve.
//
// Equations checked against Sprott's own pages (the nineteen flows), Wikipedia
// (Thomas) and dynamicmath.xyz (Dadras, Aizawa). Arneodo and Ueda are from
// memory of the literature and checked only by their behaviour here.
//
// A second knob has to be a real parameter. Rescaling x, y, z and time absorbs
// four coefficients, so a five-term flow has one parameter and a six-term flow
// two; a knob on an absorbed coefficient changes level and speed and nothing
// else. Sprott G's CHAR was moved for that reason.
//
// The step caps were measured on the Alchemy Lab with Secret's make BENCH=1
// (480 MHz, 2026-12-08), each set so its worst block takes about 65% of its time.

#include <math.h>
#include "chaos_core/OdeModel.h"
#include "chaos_core/PitchTablesSecondTwelve.h"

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
    class ChaosRikitake : public OdeModel<3, ChaosRikitake> {
    public:
        ChaosRikitake() {
            name = "RIKITAKE"; chaosLabel = "m"; charLabel = "a";
            // Reversed, so CHAOS up is more chaotic as on every other model:
            // measured, mu above ~2.6 is a period-3 band and below ~2.2 chaos.
            chaosMin = 2.9f;  chaosMax = 1.0f;
            charMin  = 3.0f;  charMax  = 7.0f;
            dtBase = 0.02f;  divergeBound = 200.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 730000.0f;   // measured on the Alchemy Lab (480 MHz, 2026-12-08): no push took 44% of a block at 500k, scaled to ~65%; ~420 cyc/step
            modScale = 0.2f;  modMin = chaosMin; modMax = chaosMax;
            gainL = 0.247f; gainR = 0.492f;   // measured, characterise
            xMin = -8.7f; xRange = 17.8f; yMin = -5.2f; yRange = 10.2f;
            cvScaleX = 0.5f; cvScaleY = 0.9f;
            pitchClass = PITCH_INCOHERENT;   // reversals, as Lorenz's lobes
            // tameGain 0: through y at 0.3 it locks at mu 2, a 5 (clarity 0.19 -> 1.00,
            // control 7%), but over the range it settles on an orbit two octaves
            // from the note. TAME leaves it free, as it does Lorenz.
            pitchGrid  = &kPitchGrid_RIKITAKE;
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
    class ChaosShimizuMorioka : public OdeModel<3, ChaosShimizuMorioka> {
    public:
        ChaosShimizuMorioka() {
            name = "SHIMIZU MORIOKA"; chaosLabel = "l"; charLabel = "a";
            chaosMin = 0.4f;  chaosMax = 0.95f;   // measured: period-1, 2, 4 cascade below ~0.6
            charMin  = 0.3f;  charMax  = 0.5f;
            dtBase = 0.05f;  divergeBound = 100.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 770000.0f;   // measured on the Alchemy Lab (480 MHz, 2026-12-08): no push took 42% of a block at 500k, scaled to ~65%; ~400 cyc/step
            modScale = 0.05f; modMin = chaosMin; modMax = chaosMax;
            gainL = 1.141f; gainR = 1.233f;   // measured, characterise
            xMin = -1.5f; xRange = 3.0f; yMin = -1.0f; yRange = 2.7f;
            cvScaleX = 3.0f; cvScaleY = 2.8f;
            pitchClass = PITCH_INCOHERENT;
            // tameGain 0: through z at 0.3 it locks at lambda 0.81, alpha 0.375 (clarity
            // 0.14 -> 1.00, control 19%) and nowhere else in the range (0.40-0.48 with
            // or without). TAME leaves it free, as it does Lorenz.
            pitchGrid  = &kPitchGrid_SHIMIZU_MORIOKA;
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
    class ChaosGenesioTesi : public OdeModel<3, ChaosGenesioTesi> {
    public:
        ChaosGenesioTesi() {
            name = "GENESIO TESI"; chaosLabel = "a"; charLabel = "b";
            // Measured: escapes to infinity in the corner a < ~0.48 with b < ~1.05,
            // right against the chaotic band. Trimmed to a sliver, kept as an edge
            // that stutters (re-seeds), as Chua's corner is.
            chaosMin = 0.42f; chaosMax = 0.55f;
            charMin  = 1.04f; charMax  = 1.2f;
            dtBase = 0.05f;  divergeBound = 50.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 550000.0f;   // measured on the Alchemy Lab (480 MHz, 2026-12-08): TAME 1 took 59% of a block at 500k, scaled to ~65%; ~435 cyc/step
            modScale = 0.02f; modMin = chaosMin; modMax = chaosMax;
            gainL = 1.511f; gainR = 1.870f;   // measured, characterise
            xMin = -0.6f; xRange = 1.9f; yMin = -0.7f; yRange = 1.7f;
            cvScaleX = 3.5f; cvScaleY = 4.5f;
            pitchClass = PITCH_COHERENT;
            tameGain = 0.1f; tameVar = 1;   // TAME through y: clarity 0.58 -> 1.00, control 11%
            pitchGrid  = &kPitchGrid_GENESIO_TESI;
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

    // ─── Arneodo–Coullet–Tresser ──────────────────────────────────────────────
    // Jerk system: x''' = -x'' - b x' + a x - x^3.  Chaotic at a 5.5, b 3.5.
    // Two mirror-image spirals (x -> -x) that merge into one double scroll.
    // CHAOS = a, CHAR = b.
    class ChaosArneodo : public OdeModel<3, ChaosArneodo> {
    public:
        ChaosArneodo() {
            name = "ARNEODO"; chaosLabel = "a"; charLabel = "b";
            chaosMin = 3.0f;  chaosMax = 5.4f;   // measured: escapes above, sooner at low b
            charMin  = 3.3f;  charMax  = 4.5f;
            dtBase = 0.02f;  divergeBound = 100.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 730000.0f;   // measured on the Alchemy Lab (480 MHz, 2026-12-08): no push took 44% of a block at 500k, scaled to ~65%; ~416 cyc/step
            modScale = 0.4f;  modMin = chaosMin; modMax = chaosMax;
            gainL = 0.514f; gainR = 0.457f;   // measured, characterise
            xMin = -3.9f; xRange = 7.8f; yMin = -6.8f; yRange = 13.6f;
            cvScaleX = 1.3f; cvScaleY = 0.73f;
            pitchClass = PITCH_INCOHERENT;   // the double scroll switches lobes: free clarity 0.14-0.19
            // tameGain 0: feedback cleaned it only by forcing (clarity 1.00 at 142% control
            // through x, 0.7 at 67%). TAME leaves it free.
            pitchGrid  = &kPitchGrid_ARNEODO;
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

    // ─── Ueda ─────────────────────────────────────────────────────────────────
    // x'' + k x' + x^3 = B cos(phi), phi' = 1: Duffing with no linear spring.
    // Ueda's "randomly transitional" attractor is at k 0.05, B 7.5. Forced, so
    // its pitch is the drive's. CHAOS = B, CHAR = k (damping).
    class ChaosUeda : public OdeModel<3, ChaosUeda> {
    public:
        ChaosUeda() {
            name = "UEDA"; chaosLabel = "B"; charLabel = "k";
            chaosMin = 2.0f;  chaosMax = 13.0f;
            charMin  = 0.02f; charMax  = 0.3f;
            dtBase = 0.05f;  divergeBound = 100.0f;
            simRateMin = 100.0f; simRateMax = 10000.0f;
            maxStepsPerSecond = 290000.0f;   // measured on the Alchemy Lab (480 MHz, 2026-12-08): TAME 1 took 56% of a block at 250k, scaled to ~65%; ~930 cyc/step (cos)
            modScale = 1.0f;  modMin = chaosMin; modMax = chaosMax;
            gainL = 0.466f; gainR = 0.284f;   // measured, characterise
            xMin = -4.1f; xRange = 8.2f; yMin = -8.5f; yRange = 17.0f;
            cvScaleX = 1.2f; cvScaleY = 0.58f;
            pitchClass = PITCH_FORCED;   // pitch is the drive's; free clarity 0.69-0.71
            tameGain = 0.1f;   // TAME through x: clarity 0.70 -> 1.00, control under 1%
            pitchGrid  = &kPitchGrid_UEDA;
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
    class ChaosSprottK : public OdeModel<3, ChaosSprottK> {
    public:
        ChaosSprottK() {
            name = "SPROTT K"; chaosLabel = "a"; charLabel = "b";
            chaosMin = 0.18f; chaosMax = 0.38f;   // measured: escapes above ~0.39
            charMin  = 0.6f;  charMax  = 1.3f;
            dtBase = 0.05f;  divergeBound = 100.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 580000.0f;   // measured on the Alchemy Lab (480 MHz, 2026-12-08): TAME 1 took 56% of a block at 500k, scaled to ~65%; ~423 cyc/step
            modScale = 0.05f; modMin = chaosMin; modMax = chaosMax;
            gainL = 0.445f; gainR = 0.395f;   // measured, characterise
            xMin = -4.4f; xRange = 8.8f; yMin = -4.2f; yRange = 8.4f;
            cvScaleX = 1.1f; cvScaleY = 1.2f;
            pitchClass = PITCH_COHERENT;   // free clarity 0.86-0.87
            tameGain = 0.1f; tameVar = 2;   // TAME through z: clarity 0.87 -> 1.00, control 1%
            pitchGrid  = &kPitchGrid_SPROTT_K;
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
    class ChaosSprottG : public OdeModel<3, ChaosSprottG> {
    public:
        ChaosSprottG() {
            name = "SPROTT G"; chaosLabel = "a"; charLabel = "b";
            chaosMin = 0.2f;  chaosMax = 0.43f;   // measured: escapes above ~0.45
            charMin  = 0.7f;  charMax  = 1.9f;
            dtBase = 0.05f;  divergeBound = 100.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 600000.0f;   // measured on the Alchemy Lab (480 MHz, 2026-12-08): TAME 1 took 54% of a block at 500k, scaled to ~65%; ~403 cyc/step
            modScale = 0.05f; modMin = chaosMin; modMax = chaosMax;
            gainL = 0.581f; gainR = 0.588f;   // measured, characterise
            xMin = -3.5f; xRange = 7.0f; yMin = -3.6f; yRange = 7.3f;
            cvScaleX = 1.4f; cvScaleY = 1.4f;
            pitchClass = PITCH_INCOHERENT;   // free clarity 0.29-0.30
            tameGain = 0.3f;   // TAME through x: clarity 0.30 -> 1.00, control 6%
            pitchGrid  = &kPitchGrid_SPROTT_G;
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

    // ─── Thomas ───────────────────────────────────────────────────────────────
    // dx = sin y - b x, dy = sin z - b y, dz = sin x - c b z  (Thomas 1999, with
    // c = 1). b is the only parameter: a limit cycle below 0.329, chaos from
    // 0.208, and towards 0 a walk through a lattice of cells. c is added here,
    // z's damping against the others', to break the symmetry.
    // CHAOS = b (reversed), CHAR = c.
    class ChaosThomas : public OdeModel<3, ChaosThomas> {
    public:
        ChaosThomas() {
            name = "THOMAS"; chaosLabel = "b"; charLabel = "c";
            chaosMin = 0.28f; chaosMax = 0.08f;   // measured: a fixed point (silence) above 0.29 at high c
            charMin  = 0.5f;  charMax  = 1.4f;
            dtBase = 0.1f;   divergeBound = 200.0f;
            simRateMin = 100.0f; simRateMax = 10000.0f;
            maxStepsPerSecond = 140000.0f;   // measured on the Alchemy Lab (480 MHz, 2026-12-08): no push took 45% of a block at 100k, scaled to ~65%; ~2064 cyc/step (three sin)
            modScale = 0.03f; modMin = chaosMin; modMax = chaosMax;
            gainL = 0.431f; gainR = 0.371f;   // measured, characterise
            xMin = -9.5f; xRange = 19.0f; yMin = -9.4f; yRange = 18.8f;
            cvScaleX = 0.52f; cvScaleY = 0.53f;
            pitchClass = PITCH_INCOHERENT;   // free clarity 0.79-0.80 at b 0.19, less as b falls
            // tameGain 0: nothing below 120% control found an orbit. TAME leaves it free.
            pitchGrid  = &kPitchGrid_THOMAS;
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
    class ChaosDadras : public OdeModel<3, ChaosDadras> {
    public:
        ChaosDadras() {
            name = "DADRAS"; chaosLabel = "c"; charLabel = "a";
            chaosMin = 1.2f;  chaosMax = 2.8f;   // measured: a fixed point (silence) below ~1.15, chaos from ~1.6
            charMin  = 1.5f;  charMax  = 5.0f;
            dtBase = 0.005f; divergeBound = 500.0f;
            simRateMin = 50.0f; simRateMax = 2000.0f;
            maxStepsPerSecond = 530000.0f;   // measured on the Alchemy Lab (480 MHz, 2026-12-08): TAME 1 took 61% of a block at 500k, scaled to ~65%; ~459 cyc/step
            modScale = 0.2f;  modMin = chaosMin; modMax = chaosMax;
            gainL = 0.071f; gainR = 0.120f;   // measured, characterise
            xMin = -29.7f; xRange = 66.3f; yMin = -20.9f; yRange = 40.3f;
            cvScaleX = 0.13f; cvScaleY = 0.24f;
            pitchClass = PITCH_INCOHERENT;   // free clarity 0.14-0.19
            tameGain = 0.1f; tameVar = 1;   // TAME through y: clarity 0.17 -> 1.00 at c 1.7, a 3 (control 17%); 0.15 -> 0.42 over the range
            pitchGrid  = &kPitchGrid_DADRAS;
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

    // ─── Aizawa (Langford) ────────────────────────────────────────────────────
    // dx = (z - b) x - d y, dy = d x + (z - b) y,
    // dz = c + a z - z^3/3 - (x^2 + y^2)(1 + e z) + f z x^3
    // a 0.95, b 0.7, c 0.6, d 3.5, e 0.25, f 0.1: a sphere with a tube through
    // it. d is the spin about the axis. CHAOS = c, CHAR = d.
    class ChaosAizawa : public OdeModel<3, ChaosAizawa> {
    public:
        ChaosAizawa() {
            name = "AIZAWA"; chaosLabel = "c"; charLabel = "d";
            chaosMin = 0.48f; chaosMax = 1.0f;   // measured: a fixed point (silence) below 0.46
            charMin  = 1.0f;  charMax  = 6.0f;
            dtBase = 0.02f;  divergeBound = 50.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 500000.0f;   // measured on the Alchemy Lab (480 MHz, 2026-12-08): TAME 1 took 64% of a block at 500k, left as it was; ~488 cyc/step
            modScale = 0.1f;  modMin = chaosMin; modMax = chaosMax;
            gainL = 0.950f; gainR = 1.350f;   // measured, characterise
            xMin = -1.8f; xRange = 3.6f; yMin = -1.4f; yRange = 2.7f;
            cvScaleX = 2.7f; cvScaleY = 3.7f;
            pitchClass = PITCH_COHERENT;   // a torus: free clarity 0.71-0.72
            tameGain = 0.1f;   // TAME through x: clarity 0.71 -> 1.00, control under 1%
            pitchGrid  = &kPitchGrid_AIZAWA;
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
    class ChaosSprottP : public OdeModel<3, ChaosSprottP> {
    public:
        ChaosSprottP() {
            name = "SPROTT P"; chaosLabel = "a"; charLabel = "b";
            // Measured: period 1 at high a, a cascade into chaos as it falls, and
            // escape right behind the chaos, on a diagonal that rises with b.
            chaosMin = 3.0f;  chaosMax = 2.63f;
            charMin  = 0.82f; charMax  = 1.0f;
            dtBase = 0.05f;  divergeBound = 100.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 600000.0f;   // measured on the Alchemy Lab (480 MHz, 2026-12-08): TAME 1 took 54% of a block at 500k, scaled to ~65%; ~396 cyc/step
            modScale = 0.25f; modMin = chaosMin; modMax = chaosMax;
            gainL = 1.222f; gainR = 2.237f;   // measured, characterise
            xMin = -1.4f; xRange = 2.9f; yMin = -1.1f; yRange = 2.1f;
            cvScaleX = 3.4f; cvScaleY = 4.7f;
            pitchClass = PITCH_INCOHERENT;   // free clarity 0.34-0.52
            tameGain = 0.3f;   // TAME through x: clarity 0.43 -> 1.00, control 26%
            pitchGrid  = &kPitchGrid_SPROTT_P;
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
    class ChaosSprottH : public OdeModel<3, ChaosSprottH> {
    public:
        ChaosSprottH() {
            name = "SPROTT H"; chaosLabel = "a"; charLabel = "b";
            chaosMin = 0.24f; chaosMax = 0.5f;   // measured: escapes above 0.5. Loud at the top of both knobs
            charMin  = 0.8f;  charMax  = 1.5f;
            dtBase = 0.02f;  divergeBound = 200.0f;
            simRateMin = 50.0f; simRateMax = 4000.0f;
            maxStepsPerSecond = 770000.0f;   // measured on the Alchemy Lab (480 MHz, 2026-12-08): no push took 42% of a block at 500k, scaled to ~65%; ~400 cyc/step
            modScale = 0.06f; modMin = chaosMin; modMax = chaosMax;
            gainL = 0.366f; gainR = 0.704f;   // measured, characterise
            xMin = -6.2f; xRange = 12.4f; yMin = -3.1f; yRange = 6.2f;
            cvScaleX = 0.79f; cvScaleY = 1.6f;
            pitchClass = PITCH_INCOHERENT;   // free clarity 0.12-0.13
            // tameGain 0: through x the feedback throws it off its attractor (guard
            // re-seeds), through y and z it only forces. TAME leaves it free.
            pitchGrid  = &kPitchGrid_SPROTT_H;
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

}  // namespace chaos_core
