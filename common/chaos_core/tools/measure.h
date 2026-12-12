#pragma once
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 David Baghurst
//
// What pitch is the voice playing? Shared by the host tools that ask (tametest,
// tunewalk). Renders chaos_core::Voice through setPitch() at 48 kHz and measures
// the L output two ways: the rate of its upward zero crossings, and McLeod's
// pitch method (normalised square difference), whose peak height is the clarity
// (1 exactly periodic, ~0.8 a clear pitch with roughness, below ~0.6 weak or gone).

#include "chaos_core/Voice.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace chaos_core {
namespace measure {

constexpr float kSr = 48000.0f;
constexpr int   kBlock = 48;                 // 1 kHz control rate, as on hardware
constexpr int   kWin = 8192;

struct Est { float hz, clarity; };

// McLeod: NSDF over lags [tLo, tHi]; the first key maximum within 90% of the
// highest, refined by a parabola.
inline Est mpm(const float* x, int W, float tLo, float tHi) {
    std::vector<double> sq(W + 1, 0.0);
    double mean = 0.0;
    for (int i = 0; i < W; i++) mean += x[i];
    mean /= W;
    std::vector<float> y(W);
    for (int i = 0; i < W; i++) { y[i] = x[i] - (float)mean; sq[i + 1] = sq[i] + (double)y[i] * y[i]; }
    const int lo = std::max(2, (int)tLo), hi = std::min(W / 2, (int)tHi + 1);
    std::vector<float> n(hi + 2, 0.0f);
    for (int t = lo - 1; t <= hi + 1 && t < W; t++) {
        double r = 0.0;
        for (int i = 0; i + t < W; i++) r += (double)y[i] * y[i + t];
        const double m = (sq[W - t] - sq[0]) + (sq[W] - sq[t]);
        n[t] = (m > 0.0) ? (float)(2.0 * r / m) : 0.0f;
    }
    float best = 0.0f;
    for (int t = lo; t <= hi; t++)
        if (n[t] > n[t - 1] && n[t] >= n[t + 1] && n[t] > best) best = n[t];
    if (best <= 0.0f) return {0.0f, 0.0f};
    for (int t = lo; t <= hi; t++) {
        if (n[t] > n[t - 1] && n[t] >= n[t + 1] && n[t] >= 0.9f * best) {
            const float a = n[t - 1], b = n[t], c = n[t + 1];
            const float den = a - 2.0f * b + c;
            const float d = (den != 0.0f) ? 0.5f * (a - c) / den : 0.0f;
            return {kSr / ((float)t + d), b};
        }
    }
    return {0.0f, 0.0f};
}

struct Result { float cents, clarity, zcCents; };

// loT, hiT: McLeod's period search, in periods of the note asked for.
inline Result play(ChaosBase* a, float chaos, float charV, float hz, float tame,
            std::vector<float>* out = nullptr, float loT = 0.4f, float hiT = 2.5f) {
    Voice v;
    v.setSampleRate(kSr);
    v.setAlgo(a);
    const int warm = (int)(0.4f * kSr), len = 4 * kWin;
    std::vector<float> L(warm + len + kBlock), R(warm + len + kBlock);   // last block overhangs
    for (int i = 0; i < warm + len; i += kBlock) {
        v.setPitch(chaos, charV, hz, tame);
        v.render(&L[i], &R[i], kBlock);
    }
    if (out) out->assign(L.begin() + warm, L.begin() + warm + len);
    const float T = kSr / hz;
    std::vector<float> h, c;
    for (int w = 0; w < 4; w++) {
        const Est e = mpm(&L[warm + w * kWin], kWin, loT * T, hiT * T);
        h.push_back(e.hz > 0.0f ? e.hz : hz * 0.4f);   // no pitch: score as far off
        c.push_back(e.clarity);
    }
    std::sort(h.begin(), h.end());
    const float med = 0.5f * (h[1] + h[2]);
    float cl = 0.0f;
    for (float x : c) cl += x;
    double t0 = -1.0, t1 = -1.0;
    int nc = 0;
    for (int i = warm + 1; i < warm + len; i++)
        if (L[i - 1] < 0.0f && L[i] >= 0.0f) {
            const double t = i - 1 + (double)L[i - 1] / (double)(L[i - 1] - L[i]);
            if (t0 < 0.0) t0 = t;
            t1 = t; nc++;
        }
    const float zcHz = (nc > 1) ? (float)((nc - 1) * kSr / (t1 - t0)) : 0.0f;
    return {1200.0f * std::log2(med / hz), cl / 4.0f,
            zcHz > 0.0f ? 1200.0f * std::log2(zcHz / hz) : 9999.0f};
}

}  // namespace measure
}  // namespace chaos_core
