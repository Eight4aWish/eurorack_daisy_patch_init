// SPDX-License-Identifier: MIT
// Copyright (c) 2026 David Baghurst
//
// Secret on the Noise Engineering Legio: the panel and the voice.
//
// The DSP is common/chaos_core, unchanged, as on the Alchemy Lab: twenty-four RK4
// attractors in a Voice, played through Voice::setPitch(). This file maps the
// Legio's panel onto it (David's layout, 2026-12-21; legio_chaos/README.md):
//
//   knob 1 + CV 1   CHAOS
//   knob 2 + CV 2   TAME
//   Enc CV jack     V/OCT, calibrated by the board at power-on
//   FSU jack        GATE
//
//   left switch     up: the pitched twelve; down: the wild twelve. A flip to either
//                   end jumps to that bank's last model, and the encoder steps
//                   through it, one model a click, wrapping. Middle: the encoder
//                   sets CHAR, and the bank last chosen keeps playing.
//   right switch    middle: as the left switch says. Up: the encoder is TUNE, a
//                   whole tone either side of C3, a press back to C3. Down: the
//                   envelope, AD and then SR, a press to go from one to the other.
//                   The right switch wins when both are off the middle.
//   encoder press   with the right switch in the middle: mute.
//
//   left LED        the model, in the Alchemy Lab's twelve slot colours
//   right LED       the edit menu: TUNE, AD or SR; CHAR for a second after a turn;
//                   red while muted; otherwise the envelope while gated
//
// GATE as Joy Lite's (David, 2026-12-21): the voice drones until the first gate,
// which hands the VCA to the envelope. Unmuting brings the drone back until the
// next gate. A gate re-seeds the attractor from silence only, as on the Alchemy Lab.
//
// Not here yet, as on the Alchemy Lab's first flash: anything saved over a power
// cycle (the board keeps only its own calibration), EXT DRIVE and FREEZE.

#include "engine.h"

#include "chaos_core/Registry.h"
#include "chaos_core/TuneKnob.h"
#include "chaos_core/Voice.h"

#include <math.h>
#include <stddef.h>

using namespace chaos_core;

namespace secret_legio {
namespace {

// Envelope macro ranges, as on the Alchemy Lab and the Teensy.
constexpr float kAtkMinMs = 0.5f, kAtkMaxMs = 1000.0f;
constexpr float kDecMinMs = 2.0f, kDecMaxMs = 2000.0f;
constexpr float kRelMinMs = 2.0f, kRelMaxMs = 4000.0f;

// CHAR, AD and SR cross their whole range in 64 clicks.
constexpr float kValueStep = 1.0f / 64.0f;

// TUNE: Noise Engineering's own fine step, open-legio's ENC_SCALE_FINE at four raw
// counts to a click: 1/800 octave, 1.5 cents. A whole tone either side of C3, the
// Alchemy Lab's TUNE knob's reach (chaos_core/TuneKnob.h).
constexpr float kTuneStepSemis = 12.0f / 800.0f;
constexpr float kTuneMaxSemis  = TuneKnob::kSemitones;

// Mute, and its undoing, as a fade this long: short enough to read as immediate.
constexpr float kMuteRampMs = 5.0f;

// How long the right LED shows CHAR after the encoder sets it.
constexpr float kCharShowS = 1.0f;

// How much of a block to spend, as on the Alchemy Lab (secret.cpp): the step caps
// put each model's worst block at about 65% of that board's, the same H750 at
// 480 MHz, and Secret spends about 80%.
constexpr float kBlockShare = 0.80f;
constexpr float kCapScale   = kBlockShare / 0.65f;

enum : int32_t { SW_DOWN = 0, SW_MID = 1, SW_UP = 2 };

// One colour per slot, the same on both banks: the Alchemy Lab's kSlotColors.
constexpr Rgb kSlotColors[kListSize] = {
    {0xFF, 0x60, 0x00},   // orange   Rossler          Genesio-Tesi
    {0xFF, 0xFF, 0x40},   // yellow   Van der Pol      Sprott P
    {0x40, 0x80, 0xFF},   // blue     Sprott K         Lorenz
    {0xFF, 0x00, 0xC0},   // magenta  Ueda             Chua
    {0x00, 0xFF, 0x60},   // green    Duffing          Sprott G
    {0xFF, 0xFF, 0xFF},   // white    Coupled Rossler  Shimizu-Morioka
    {0xFF, 0x00, 0x00},   // red      Pendulum         Rikitake
    {0x00, 0xD0, 0xFF},   // cyan     Aizawa           Lorenz-Lu-Chen
    {0x80, 0x00, 0xFF},   // violet   Moore-Spiegel    Arneodo
    {0xA0, 0xFF, 0x00},   // lime     Brusselator      Dadras
    {0xFF, 0x60, 0x90},   // pink     Colpitts         Sprott H
    {0x00, 0xFF, 0xC0}};  // teal     Thomas           Hindmarsh-Rose

// The right LED's colours. CHAR is the Alchemy Lab's CHAR ring, TUNE its TUNE ring.
constexpr Rgb kTuneColor   = {0xFF, 0xB0, 0x40};
constexpr Rgb kTuneCentre  = {0x00, 0xFF, 0x00};   // exactly C3
constexpr Rgb kAdColor     = {0xFF, 0xC0, 0x00};
constexpr Rgb kSrColor     = {0x00, 0xC0, 0xFF};
constexpr Rgb kCharColor   = {0x40, 0xA0, 0xFF};
constexpr Rgb kEnvColor    = {0x80, 0x80, 0x80};
constexpr Rgb kMutedColor  = {0xFF, 0x00, 0x00};   // Noise Engineering's: muted is red
constexpr Rgb kOff         = {0x00, 0x00, 0x00};

Voice voice;
float sampleRate      = 48000.0f;
float cyclesPerSample = 10000.0f;   // CPU cycles per audio sample, set in init()

uint8_t  list           = LIST_PITCHED;   // the bank playing
uint8_t  slot[kLists]   = {0, 0};         // each bank's place
float    charN          = 0.5f;           // CHAR, 0..1 of the model's range
float    tuneSemis      = 0.0f;           // TUNE, semitones from C3
float    env[2]         = {0.4f, 0.5f};   // AD, SR, 0..1
uint8_t  envPage        = 0;              // 0 AD, 1 SR
bool     muted          = false;
float    muteGain       = 1.0f;
bool     gateSeen       = false;          // a gate since power-on or the last unmute
bool     gatePrev       = false;
int32_t  swlPrev        = -1;
uint32_t charShowLeft   = 0;              // samples left of showing CHAR

// The Cortex-M7's cycle counter, for the load governor. open-legio doesn't use it.
// Built for a computer (tools/panel_test.cpp) it reads 0, and the governor never acts.
#if defined(__arm__)
volatile uint32_t& Reg(uint32_t addr) { return *reinterpret_cast<volatile uint32_t*>(addr); }
uint32_t Cycles() { return Reg(0xE0001004u); }   // DWT CYCCNT
void StartCycles() {
    Reg(0xE000EDFCu) |= 1u << 24;      // DEMCR TRCENA
    Reg(0xE0001FB0u) = 0xC5ACCE55u;    // DWT LAR: the M7's DWT is locked at reset
    Reg(0xE0001004u) = 0u;
    Reg(0xE0001000u) |= 1u;            // DWT CTRL CYCCNTENA
}
#else
uint32_t Cycles() { return 0u; }
void StartCycles() {}
#endif

// A plain clamp passes NaN through; these send it to the low end.
float Clamp(float v, float lo, float hi) { return !(v > lo) ? lo : (v > hi ? hi : v); }
float Clamp01(float v) { return Clamp(v, 0.0f, 1.0f); }

float ExpoMap(float n, float lo, float hi) { return lo * powf(hi / lo, n); }

Rgb Scale(Rgb c, float k) {
    k = Clamp01(k);
    return {(uint8_t)(c.r * k), (uint8_t)(c.g * k), (uint8_t)(c.b * k)};
}

// The load governor, as on the Alchemy Lab (secret.cpp): if a block runs long, run
// fewer integration steps -- the pitch goes flat -- rather than overrun. It
// throttles above 92% of a block and gives the steps back only under 70%.
void GovernLoad(uint32_t elapsed, int n) {
    const float budget = (float)n * cyclesPerSample;
    const float used   = (float)elapsed;
    float sc = voice.loadScale();
    if (used > 0.92f * budget) {
        sc *= 0.85f;
        if (sc < 0.02f) sc = 0.02f;
    } else if (used < 0.70f * budget && sc < 1.0f) {
        sc += 0.02f;
        if (sc > 1.0f) sc = 1.0f;
    }
    voice.setLoadScale(sc);
}

// The encoder and the switches: what this block's clicks and press do.
void ReadPanel(const Panel& p) {
    // A flip of the left switch to either end picks that bank, on the model it
    // was left at.
    if (p.swl != swlPrev) {
        if (p.swl == SW_UP)        list = LIST_PITCHED;
        else if (p.swl == SW_DOWN) list = LIST_WILD;
        swlPrev = p.swl;
    }

    const int32_t d = p.detents;
    if (p.swr == SW_UP) {                                    // TUNE
        if (p.press) tuneSemis = 0.0f;
        tuneSemis = Clamp(tuneSemis + (float)d * kTuneStepSemis, -kTuneMaxSemis, kTuneMaxSemis);
    } else if (p.swr == SW_DOWN) {                           // envelope: AD, SR
        if (p.press) envPage ^= 1u;
        env[envPage] = Clamp01(env[envPage] + (float)d * kValueStep);
    } else {
        if (p.press) {
            muted = !muted;
            if (!muted) gateSeen = false;                    // drone until the next gate
        }
        if (p.swl == SW_MID) {                               // CHAR
            if (d != 0) {
                charN = Clamp01(charN + (float)d * kValueStep);
                charShowLeft = (uint32_t)(kCharShowS * sampleRate);
            }
        } else if (d != 0) {                                 // the bank's models
            const int32_t s = ((int32_t)slot[list] + d) % (int32_t)kListSize;
            slot[list] = (uint8_t)(s < 0 ? s + (int32_t)kListSize : s);
        }
    }

    if (p.gate && !gatePrev) gateSeen = true;
    gatePrev = p.gate;
}

Leds Lights(const Panel& p) {
    Leds l;
    l.left = kSlotColors[slot[list] % kListSize];
    if (p.swr == SW_UP) {
        const float a = fabsf(tuneSemis);
        l.right = a < 0.5f * kTuneStepSemis ? kTuneCentre
                                            : Scale(kTuneColor, 0.15f + 0.85f * a / kTuneMaxSemis);
    } else if (p.swr == SW_DOWN) {
        l.right = Scale(envPage ? kSrColor : kAdColor, 0.1f + 0.9f * env[envPage]);
    } else if (muted) {
        l.right = kMutedColor;
    } else if (charShowLeft > 0) {
        l.right = Scale(kCharColor, 0.1f + 0.9f * charN);
    } else if (gateSeen) {
        l.right = Scale(kEnvColor, voice.envLevel());
    } else {
        l.right = kOff;
    }
    return l;
}

}  // namespace

void init(float sr, float cpuHz) {
    sampleRate      = sr > 0.0f ? sr : 48000.0f;
    cyclesPerSample = cpuHz / sampleRate;
    StartCycles();
    scaleStepCaps(kCapScale);        // before any audio
    voice.setSampleRate(sampleRate);
    voice.setAlgo(algos[kPanel[list][slot[list]]]);
    voice.setReseedOnGate(true);     // a gate re-seeds, from silence only
}

Leds block(const Panel& p, float* outL, float* outR, int n) {
    const uint32_t t0 = Cycles();

    ReadPanel(p);

    ChaosBase* a = algos[kPanel[list][slot[list] % kListSize]];
    voice.setAlgo(a);                // a no-op unless it changed
    voice.setEnvEnabled(gateSeen);
    voice.setEnvGate(p.gate);
    voice.setEnvADSR(ExpoMap(env[0], kAtkMinMs, kAtkMaxMs), ExpoMap(env[0], kDecMinMs, kDecMaxMs),
                     env[1], ExpoMap(env[1], kRelMinMs, kRelMaxMs));

    const float chaos = a->chaosMin + Clamp01(p.k1) * (a->chaosMax - a->chaosMin);
    const float charV = a->charMin + charN * (a->charMax - a->charMin);
    const float volts = Clamp(p.voct, -5.0f, 10.0f);
    const float hz    = TuneKnob::kCentreHz * exp2f(tuneSemis / 12.0f + volts);
    voice.setPitch(chaos, charV, hz, Clamp01(p.k2));

    voice.render(outL, outR, n);

    // Mute, as a short fade either way.
    const float target = muted ? 0.0f : 1.0f;
    if (muteGain != target || muted) {
        const float step = 1000.0f / (kMuteRampMs * sampleRate);
        for (int i = 0; i < n; i++) {
            if (muteGain < target) muteGain = muteGain + step > target ? target : muteGain + step;
            else if (muteGain > target) muteGain = muteGain - step < target ? target : muteGain - step;
            outL[i] *= muteGain;
            outR[i] *= muteGain;
        }
    }

    GovernLoad(Cycles() - t0, n);

    charShowLeft = charShowLeft > (uint32_t)n ? charShowLeft - (uint32_t)n : 0u;
    return Lights(p);
}

}  // namespace secret_legio

// ── The C++ runtime that open-legio leaves out ─────────────────────────────────
// open-legio links with -nostdlib and no libstdc++. chaos_core's models have a
// virtual destructor, so the compiler wants a deleting destructor's operator delete
// and a pure-virtual handler, and registers each global model's destructor to run
// at exit. Nothing is ever deleted and main() never returns, so these do nothing.
// A computer's build (tools/panel_test.cpp) has a C++ runtime of its own.
#if defined(__arm__)
void operator delete(void*) noexcept {}
void operator delete(void*, size_t) noexcept {}
extern "C" void __cxa_pure_virtual() { for (;;) {} }
extern "C" int atexit(void (*)(void)) { return 0; }
#endif
