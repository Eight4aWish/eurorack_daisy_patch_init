// SPDX-License-Identifier: MIT
// Copyright (c) 2026 David Baghurst
//
// Joy on the Noise Engineering Legio: the panel and the voice.
//
// The DSP is Mutable Instruments' Braids (deps/mutable/eurorack, MIT), all 48
// models, unchanged, at its own 96 kHz in its own blocks of 24, as on Joy. The
// models are Joy's eight banks, in Joy's order. This file maps the Legio's panel
// onto it, with the same gestures as Secret on the Legio (David, 2026-12-28;
// legio_braids/README.md):
//
//   knob 1 + CV 1   TIMBRE
//   knob 2 + CV 2   COLOR
//   Enc CV jack     V/OCT, calibrated by the board at power-on
//   FSU jack        GATE: strikes the model and opens the envelope
//   In L            FM, Braids' FM jack (In R is not used)
//
//   left switch     up: banks 1-4, ANALOG, SYNC+3X, STACK+FM, FLT+VOX (27 models).
//                   Down: banks 5-8, PHYSIC, PERCUS, WAVES, NOISE (21 models). A
//                   flip to either end goes back to the model that half was left
//                   on, and the encoder steps through the half, one model a click,
//                   wrapping. Middle: the encoder sets FM depth, none at
//                   power-on so the audio can be blended in (David, 2026-12-28),
//                   and the model last chosen keeps playing.
//   right switch    middle: as the left switch says. Up: the encoder is TUNE, fine
//                   only, a whole tone either side, a press back to true. Down: the
//                   envelope, ATTACK and then DECAY, a press to go from one to the
//                   other. The right switch wins when both are off the middle.
//   encoder press   with the right switch in the middle: mute.
//
//   left LED        the bank, in its own colour: warm for the top half, cool for
//                   the bottom. Dark in an edit mode: TUNE, the envelope, FM depth.
//   right LED       the model in the bank, in Secret's first eight slot colours;
//                   in an edit mode, the setting.
//   muted           both LEDs dark, unless an edit mode is showing its setting.
//
// GATE as Joy Lite's: the voice drones until the first gate, which hands the VCA
// to the envelope. Unmuting brings the drone back until the next gate.
//
// Not here, as on Secret: anything saved over a power cycle (the board keeps only
// its own calibration).

#include "engine.h"

#include "braids/macro_oscillator.h"
#include "joy_dsp.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

namespace joy_legio {
namespace {

using Shape = braids::MacroOscillatorShape;

// ── Joy's eight banks (daisy_braids_oled/src/main.cpp) ─────────────────────────
constexpr int kBankCount   = 8;
constexpr int kMaxPerBank  = 8;
constexpr int kHalfBanks   = 4;   // banks 1-4 up, 5-8 down

struct Bank {
    uint8_t count;
    Shape   shapes[kMaxPerBank];
};

constexpr Bank kBanks[kBankCount] = {
    // ANALOG
    {6, {braids::MACRO_OSC_SHAPE_CSAW, braids::MACRO_OSC_SHAPE_MORPH,
         braids::MACRO_OSC_SHAPE_SAW_SQUARE, braids::MACRO_OSC_SHAPE_SINE_TRIANGLE,
         braids::MACRO_OSC_SHAPE_SQUARE_SUB, braids::MACRO_OSC_SHAPE_SAW_SUB}},
    // SYNC+3X
    {6, {braids::MACRO_OSC_SHAPE_SQUARE_SYNC, braids::MACRO_OSC_SHAPE_SAW_SYNC,
         braids::MACRO_OSC_SHAPE_TRIPLE_SAW, braids::MACRO_OSC_SHAPE_TRIPLE_SQUARE,
         braids::MACRO_OSC_SHAPE_TRIPLE_TRIANGLE, braids::MACRO_OSC_SHAPE_TRIPLE_SINE}},
    // STACK+FM
    {8, {braids::MACRO_OSC_SHAPE_BUZZ, braids::MACRO_OSC_SHAPE_TRIPLE_RING_MOD,
         braids::MACRO_OSC_SHAPE_SAW_SWARM, braids::MACRO_OSC_SHAPE_SAW_COMB,
         braids::MACRO_OSC_SHAPE_HARMONICS, braids::MACRO_OSC_SHAPE_FM,
         braids::MACRO_OSC_SHAPE_FEEDBACK_FM, braids::MACRO_OSC_SHAPE_CHAOTIC_FEEDBACK_FM}},
    // FLT+VOX
    {7, {braids::MACRO_OSC_SHAPE_DIGITAL_FILTER_LP, braids::MACRO_OSC_SHAPE_DIGITAL_FILTER_PK,
         braids::MACRO_OSC_SHAPE_DIGITAL_FILTER_BP, braids::MACRO_OSC_SHAPE_DIGITAL_FILTER_HP,
         braids::MACRO_OSC_SHAPE_VOSIM, braids::MACRO_OSC_SHAPE_VOWEL,
         braids::MACRO_OSC_SHAPE_VOWEL_FOF}},
    // PHYSIC
    {4, {braids::MACRO_OSC_SHAPE_PLUCKED, braids::MACRO_OSC_SHAPE_BOWED,
         braids::MACRO_OSC_SHAPE_BLOWN, braids::MACRO_OSC_SHAPE_FLUTED}},
    // PERCUS
    {6, {braids::MACRO_OSC_SHAPE_STRUCK_BELL, braids::MACRO_OSC_SHAPE_STRUCK_DRUM,
         braids::MACRO_OSC_SHAPE_KICK, braids::MACRO_OSC_SHAPE_CYMBAL,
         braids::MACRO_OSC_SHAPE_SNARE, braids::MACRO_OSC_SHAPE_QUESTION_MARK}},
    // WAVES
    {4, {braids::MACRO_OSC_SHAPE_WAVETABLES, braids::MACRO_OSC_SHAPE_WAVE_MAP,
         braids::MACRO_OSC_SHAPE_WAVE_LINE, braids::MACRO_OSC_SHAPE_WAVE_PARAPHONIC}},
    // NOISE
    {7, {braids::MACRO_OSC_SHAPE_FILTERED_NOISE, braids::MACRO_OSC_SHAPE_TWIN_PEAKS_NOISE,
         braids::MACRO_OSC_SHAPE_CLOCKED_NOISE, braids::MACRO_OSC_SHAPE_GRANULAR_CLOUD,
         braids::MACRO_OSC_SHAPE_PARTICLE_NOISE, braids::MACRO_OSC_SHAPE_DIGITAL_MODULATION,
         braids::MACRO_OSC_SHAPE_TOY}},
};

constexpr int HalfCount(int half) {
    int n = 0;
    for (int b = 0; b < kHalfBanks; b++) n += kBanks[half * kHalfBanks + b].count;
    return n;
}
constexpr int kHalfCount[2] = {HalfCount(0), HalfCount(1)};
static_assert(kHalfCount[0] == 27 && kHalfCount[1] == 21, "Joy's banks: 27 up, 21 down");

// The bank, and the model in it, at a place in a half.
struct Where { int bank, model; };
Where Locate(int half, int pos) {
    int b = half * kHalfBanks;
    while (pos >= kBanks[b].count) { pos -= kBanks[b].count; b++; }
    return {b, pos};
}

// ── Settings ───────────────────────────────────────────────────────────────────
// Joy Lite's envelope: 1 ms to 6 s, on a square law, as its two knobs.
constexpr float kEnvMaxMs = 6000.0f;

// FM depth, ATTACK and DECAY cross their whole range in 64 clicks.
constexpr float kValueStep = 1.0f / 64.0f;

// TUNE: Noise Engineering's own fine step, as on Secret: 1/800 octave, 1.5 cents a
// click, and a whole tone either side at most.
constexpr float kTuneStepSemis = 12.0f / 800.0f;
constexpr float kTuneMaxSemis  = 2.0f;

// 0 V is C3, MIDI 48, as on Joy (VOCT_BASE_MIDI).
constexpr int32_t kBaseNoteQ7 = 48 << 7;

// Mute, and its undoing, as a fade this long, as on Secret.
constexpr float kMuteRampMs = 5.0f;

enum : int32_t { SW_DOWN = 0, SW_MID = 1, SW_UP = 2 };

// The left LED: each bank its own colour, warm up top, cool below.
constexpr Rgb kBankColors[kBankCount] = {
    {0xFF, 0xFF, 0xFF},   // ANALOG    white
    {0xFF, 0xFF, 0x40},   // SYNC+3X   yellow
    {0xFF, 0x60, 0x00},   // STACK+FM  orange
    {0xFF, 0x00, 0x00},   // FLT+VOX   red
    {0x00, 0xFF, 0x60},   // PHYSIC    green
    {0x00, 0xD0, 0xFF},   // PERCUS    cyan
    {0x40, 0x80, 0xFF},   // WAVES     blue
    {0x80, 0x00, 0xFF}};  // NOISE     violet

// The right LED: the model in its bank, in Secret's first eight slot colours.
constexpr Rgb kModelColors[kMaxPerBank] = {
    {0xFF, 0x60, 0x00},   // 1 orange
    {0xFF, 0xFF, 0x40},   // 2 yellow
    {0x40, 0x80, 0xFF},   // 3 blue
    {0xFF, 0x00, 0xC0},   // 4 magenta
    {0x00, 0xFF, 0x60},   // 5 green
    {0xFF, 0xFF, 0xFF},   // 6 white
    {0xFF, 0x00, 0x00},   // 7 red
    {0x00, 0xD0, 0xFF}};  // 8 cyan

// The right LED in an edit mode: Secret's, with FM depth in CHAR's colour, the
// left switch's middle on both.
constexpr Rgb kTuneColor   = {0xFF, 0xB0, 0x40};
constexpr Rgb kTuneCentre  = {0x00, 0xFF, 0x00};   // true pitch
constexpr Rgb kAttackColor = {0xFF, 0xC0, 0x00};
constexpr Rgb kDecayColor  = {0x00, 0xC0, 0xFF};
constexpr Rgb kFmColor     = {0x40, 0xA0, 0xFF};
constexpr Rgb kOff         = {0x00, 0x00, 0x00};

braids::MacroOscillator osc;
joy::AdEnvelope         env;
uint8_t                 syncBuffer[kBlockSize];
int16_t                 renderBuffer[kBlockSize];

float   sampleRate   = kSampleRate;
int     half         = 0;             // 0 top, 1 bottom
int     pos[2]       = {0, 0};        // each half's place, 0..its count - 1
float   tuneSemis    = 0.0f;          // TUNE, semitones from true
float   envN[2]      = {0.0f, 0.3f};  // ATTACK, DECAY, 0..1: 1 ms and 0.5 s
uint8_t envPage      = 0;             // 0 ATTACK, 1 DECAY
float   fmDepth      = 0.0f;          // 0..1 of Braids' full depth: none at power-on, to blend in
bool    muted        = false;
float   muteGain     = 1.0f;
bool    gatePrev     = false;
int32_t swlPrev      = -1;

// A plain clamp passes NaN through; these send it to the low end.
float Clamp(float v, float lo, float hi) { return !(v > lo) ? lo : (v > hi ? hi : v); }
float Clamp01(float v) { return Clamp(v, 0.0f, 1.0f); }

Rgb Scale(Rgb c, float k) {
    k = Clamp01(k);
    return {(uint8_t)(c.r * k), (uint8_t)(c.g * k), (uint8_t)(c.b * k)};
}

int Wrap(int v, int n) { v %= n; return v < 0 ? v + n : v; }

// The encoder and the switches: what this block's clicks and press do.
void ReadPanel(const Panel& p) {
    if (p.swl != swlPrev) {
        if (p.swl == SW_UP)        half = 0;
        else if (p.swl == SW_DOWN) half = 1;
        swlPrev = p.swl;
    }

    const int32_t d = p.detents;
    if (p.swr == SW_UP) {                                    // TUNE
        if (p.press) tuneSemis = 0.0f;
        tuneSemis = Clamp(tuneSemis + (float)d * kTuneStepSemis, -kTuneMaxSemis, kTuneMaxSemis);
    } else if (p.swr == SW_DOWN) {                           // ATTACK, DECAY
        if (p.press) envPage ^= 1u;
        envN[envPage] = Clamp01(envN[envPage] + (float)d * kValueStep);
    } else {
        if (p.press) {
            muted = !muted;
            if (!muted) env.Init(sampleRate);                // drone until the next gate
        }
        if (p.swl == SW_MID) {                               // FM depth
            fmDepth = Clamp01(fmDepth + (float)d * kValueStep);
        } else if (d != 0) {                                 // the half's models
            pos[half] = Wrap(pos[half] + (int)d, kHalfCount[half]);
        }
    }
}

// Playing, the left LED is the bank and the right the model in it. In an edit mode
// the left is dark and the right shows the setting. Muted and playing, both dark.
Leds Lights(const Panel& p) {
    Leds l{kOff, kOff};
    if (p.swr == SW_UP) {
        const float a = fabsf(tuneSemis);
        l.right = a < 0.5f * kTuneStepSemis ? kTuneCentre
                                            : Scale(kTuneColor, 0.15f + 0.85f * a / kTuneMaxSemis);
    } else if (p.swr == SW_DOWN) {
        l.right = Scale(envPage ? kDecayColor : kAttackColor, 0.1f + 0.9f * envN[envPage]);
    } else if (p.swl == SW_MID) {
        l.right = Scale(kFmColor, 0.1f + 0.9f * fmDepth);
    } else if (!muted) {
        const Where w = Locate(half, pos[half]);
        l.left  = kBankColors[w.bank];
        l.right = kModelColors[w.model];
    }
    return l;
}

}  // namespace

void init(float sr) {
    sampleRate = sr > 0.0f ? sr : kSampleRate;
    osc.Init();
    env.Init(sampleRate);
    const Where w = Locate(half, pos[half]);
    osc.set_shape(kBanks[w.bank].shapes[w.model]);
}

Leds block(const Panel& p, float* out, int n) {
    if (n > kBlockSize) n = kBlockSize;

    ReadPanel(p);

    const Where w = Locate(half, pos[half]);
    osc.set_shape(kBanks[w.bank].shapes[w.model]);   // strikes, if it changed

    // GATE: a rising edge strikes the model (its own envelope, on the percussive
    // ones) and opens the VCA's.
    const bool rising = p.gate && !gatePrev;
    gatePrev = p.gate;
    env.SetGate(p.gate);
    if (rising) osc.Strike();

    const float a = envN[0], dcy = envN[1];
    env.SetAttackDecayMs(1.0f + a * a * kEnvMaxMs, 1.0f + dcy * dcy * kEnvMaxMs);

    osc.set_parameters(joy::Float01ToParamQ15(p.k1), joy::Float01ToParamQ15(p.k2));

    // Pitch: V/OCT and TUNE, and FM at Braids' depth, once a block as on Braids.
    const float volts   = Clamp(p.voct, -5.0f, 10.0f);
    const float fmSemis = Clamp(p.fm, -1.0f, 1.0f) * fmDepth * joy::kFmDepthSemitones;
    const int32_t q7 = kBaseNoteQ7 + (int32_t)lroundf((volts * 12.0f + tuneSemis + fmSemis) * 128.0f);
    osc.set_pitch(joy::ClampI16(q7));

    memset(syncBuffer, 0, sizeof(syncBuffer));   // no sync input on the Legio
    osc.Render(syncBuffer, renderBuffer, (size_t)n);

    // The envelope, and mute as a short fade either way.
    const float target = muted ? 0.0f : 1.0f;
    const float step   = 1000.0f / (kMuteRampMs * sampleRate);
    for (int i = 0; i < n; i++) {
        if (muteGain < target) muteGain = muteGain + step > target ? target : muteGain + step;
        else if (muteGain > target) muteGain = muteGain - step < target ? target : muteGain - step;
        out[i] = (float)renderBuffer[i] * (1.0f / 32768.0f) * env.Process() * muteGain;
    }

    return Lights(p);
}

}  // namespace joy_legio
