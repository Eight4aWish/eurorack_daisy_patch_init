// Recordings of the real engine for the Secret video's three animations
// (eight4awish-video: tools/build-secret.mjs runs this and writes src/SecretData.ts).
//
//   g++ -O2 -std=c++17 -I include -I tools tools/animtakes.cpp src/Registry.cpp -o animtakes
//   ./animtakes out.json
//
// Every take is one note, 111.1 Hz at 48 kHz (432 samples a period), kept at 48
// points a period, from a Voice played through setPitch() as the firmware plays
// it. X and Y are getX() and getY(): what the outputs carry before level.
//
//   waves     Van der Pol, Rossler, Lorenz, free: the state, and each variable's
//             rate of change in the model's own time. The rate comes from the
//             model's own step, on a second instance of its class: one small step
//             forward and one back from the recorded state, halved.
//   families  all twenty-four, free, at the settings of the sketch of 2026-12-09,
//             each with its family and place in it from Registry.h's kFamily.
//   tame      Rossler as shipped: free, TAME rising, TAME full. And Lorenz with a
//             gain it does not ship with (Rossler's 0.5; its own is 0), to show
//             why. v is the variable the feedback reads, push is the term the
//             Voice adds to its equation (tameD0), and per period: `gap`, the RMS
//             of v(now) - v(one note ago) over the free take's RMS spread of v, and
//             `pushShare`, the RMS of the push over the RMS of v's rate of change.
#include "chaos_core/Registry.h"
#include "chaos_core/Voice.h"
#include <cmath>
#include <cstdio>
#include <vector>
using namespace chaos_core;

struct Spot { int m; float chaos, charV; };
static const Spot spots[] = {
  {0,5.7f,0.2f},{1,2.0f,0.5f},{2,28.0f,10.0f},{3,9.5f,14.286f},{4,0.5f,1.2f},{5,5.7f,0.25f},
  {6,1.15f,0.667f},{7,0.8f,28.0f},{8,30.0f,6.0f},{9,0.1f,0.88f},{10,5.0f,2.0f},{11,3.25f,0.006f},
  {12,2.0f,5.0f},{13,0.81f,0.375f},{14,0.44f,1.1f},{15,5.0f,3.5f},{16,7.5f,0.05f},{17,0.3f,1.0f},
  {18,0.4f,1.0f},{19,0.19f,1.0f},{20,1.7f,3.0f},{21,0.6f,3.5f},{22,2.7f,1.0f},{23,0.5f,1.0f}};

static const float SR = 48000.0f;
static const int   P = 432, STEP = 9;            // 48 points a period
static const float HZ = SR / P;
static FILE* f;

static void arr(const char* key, const std::vector<float>& a, bool last = false) {
  std::fprintf(f, "\"%s\":[", key);
  for (size_t i = 0; i < a.size(); i++) std::fprintf(f, i ? ",%.4g" : "%.4g", a[i]);
  std::fprintf(f, last ? "]" : "],");
}
static void settle(Voice& v, const Spot& s) {
  float l, r;
  for (int i = 0; i < (int)(SR * 3); i++) { if (i % 48 == 0) v.setPitch(s.chaos, s.charV, HZ, 0.0f); v.render(&l, &r, 1); }
}
static void head(const Spot& s, ChaosBase* a) {
  std::fprintf(f, "{\"id\":%d,\"name\":\"%s\",\"chaos\":%g,\"char\":%g,\"chaosLabel\":\"%s\",\"charLabel\":\"%s\",",
               s.m, a->name, s.chaos, s.charV, a->chaosLabel, a->charLabel);
}

// d(state)/d(model time) at `s0`, from the model's own stepper.
template <class M> static void rateOf(M& probe, const Spot& s, const float* s0, int n, float* d) {
  const float h = 2.0e-3f; float a[ChaosBase::kMaxState], b[ChaosBase::kMaxState];
  probe.tameD0 = probe.tameDH = probe.tameD1 = 0.0f;
  probe.setParams(s.chaos,  h, s.charV); probe.loadState(s0); probe.stepSample(); probe.saveState(a);
  probe.setParams(s.chaos, -h, s.charV); probe.loadState(s0); probe.stepSample(); probe.saveState(b);
  for (int i = 0; i < n; i++) d[i] = (a[i] - b[i]) / (2.0f * h);
}

template <class M> static void wave(const Spot& s, int periods, bool last) {
  ChaosBase* a = algos[s.m]; M probe;
  Voice v; v.setSampleRate(SR); v.setAlgo(a); v.setEnvEnabled(false);
  settle(v, s);
  float st[ChaosBase::kMaxState], d[ChaosBase::kMaxState], l, r; const int n = a->saveState(st);
  std::vector<float> S[3], D[3], X, Y;
  for (int i = 0; i < periods * P; i++) {
    if (i % 48 == 0) v.setPitch(s.chaos, s.charV, HZ, 0.0f);
    v.render(&l, &r, 1);
    if (i % STEP) continue;
    a->saveState(st); rateOf(probe, s, st, n, d);
    for (int k = 0; k < n; k++) { S[k].push_back(st[k]); D[k].push_back(d[k]); }
    X.push_back(v.getX()); Y.push_back(v.getY());
  }
  head(s, a);
  std::fprintf(f, "\"nState\":%d,\"periods\":%d,\"modelTimePerNote\":%.5g,", n, periods, v.effectiveDt() * P);
  const char* sk[] = {"s0", "s1", "s2"}; const char* dk[] = {"d0", "d1", "d2"};
  for (int k = 0; k < n; k++) { arr(sk[k], S[k]); arr(dk[k], D[k]); }
  arr("x", X); arr("y", Y, true);
  std::fprintf(f, last ? "}" : "},\n");
}

static void family(const Spot& s, int periods, bool last) {
  ChaosBase* a = algos[s.m];
  Voice v; v.setSampleRate(SR); v.setAlgo(a); v.setEnvEnabled(false);
  settle(v, s);
  std::vector<float> X, Y; float l, r;
  for (int i = 0; i < periods * P; i++) {
    if (i % 48 == 0) v.setPitch(s.chaos, s.charV, HZ, 0.0f);
    v.render(&l, &r, 1);
    if (i % STEP == 0) { X.push_back(v.getX()); Y.push_back(v.getY()); }
  }
  head(s, a);
  int fam = 0, slot = 0;                          // where Registry.h's kFamily puts it
  for (int k = 0; k < kFamilies; k++) for (int j = 0; j < kFamilySize; j++) if (kFamily[k][j] == s.m) { fam = k; slot = j; }
  std::fprintf(f, "\"periods\":%d,\"family\":%d,\"slot\":%d,\"pitched\":%s,\"tameGain\":%g,", periods, fam, slot,
               a->pitchClass == PITCH_COHERENT ? "true" : "false", a->tameGain);
  arr("x", X); arr("y", Y, true);
  std::fprintf(f, last ? "}" : "},\n");
}

static void tame(const Spot& s, float hostGain, int FREE, int RISE, int HOLD, bool last) {
  ChaosBase* a = algos[s.m];
  const float shipped = a->tameGain;
  if (hostGain > 0.0f) a->tameGain = hostGain;
  Voice v; v.setSampleRate(SR); v.setAlgo(a); v.setEnvEnabled(false);
  settle(v, s);
  const int N = (FREE + RISE + HOLD) * P;
  std::vector<float> vs(N), ps(N), X, Y, V, Pu, T; float l, r;
  for (int i = 0; i < N; i++) {
    const float per = (float)i / P;
    const float t = per < FREE ? 0.0f : (per < FREE + RISE ? (per - FREE) / RISE : 1.0f);
    if (i % 48 == 0) v.setPitch(s.chaos, s.charV, HZ, t);
    v.render(&l, &r, 1);
    vs[i] = a->tameState(); ps[i] = a->tameD0;
    if (i % STEP == 0) { X.push_back(v.getX()); Y.push_back(v.getY()); V.push_back(vs[i]); Pu.push_back(ps[i]); }
  }
  const float eff = v.effectiveDt(), K = v.feedbackGain();
  double mean = 0, var = 0;
  for (int i = 0; i < FREE * P; i++) mean += vs[i];
  mean /= FREE * P;
  for (int i = 0; i < FREE * P; i++) var += (vs[i] - mean) * (vs[i] - mean);
  var /= FREE * P;
  std::vector<float> gap, share;
  for (int p = 0; p < FREE + RISE + HOLD; p++) {
    double g = 0, pu = 0, ra = 0;
    for (int i = p * P; i < (p + 1) * P; i++) {
      if (p) g += std::pow(vs[i] - vs[i - P], 2);
      pu += (double)ps[i] * ps[i];
      if (i) ra += std::pow((vs[i] - vs[i - 1]) / eff, 2);
    }
    gap.push_back(p ? (float)std::sqrt(g / P / var) : 0.0f);
    share.push_back(ra > 1e-12 * P ? (float)std::sqrt(pu / ra) : 0.0f);
  }
  head(s, a);
  std::fprintf(f, "\"free\":%d,\"rise\":%d,\"hold\":%d,\"gain\":%g,\"shippedGain\":%g,\"tameVar\":%d,\"K\":%.4g,\"spread\":%.4g,",
               FREE, RISE, HOLD, a->tameGain, shipped, a->tameVar, K, std::sqrt(var));
  arr("x", X); arr("y", Y); arr("v", V); arr("push", Pu); arr("gap", gap); arr("pushShare", share, true);
  std::fprintf(f, last ? "}" : "},\n");
  a->tameGain = shipped;
}

int main(int argc, char** argv) {
  if (argc < 2) { std::fprintf(stderr, "usage: animtakes out.json\n"); return 1; }
  f = std::fopen(argv[1], "w");
  std::fprintf(f, "{\"pts\":%d,\"hz\":%.4f,\n\"waves\":[\n", P / STEP, HZ);
  wave<ChaosVanDerPol>(spots[1], 32, false);
  wave<ChaosRossler>(spots[0], 48, false);
  wave<ChaosLorenz>(spots[2], 64, true);
  std::fprintf(f, "],\n\"familyNames\":[");
  for (int k = 0; k < kFamilies; k++) std::fprintf(f, k ? ",\"%s\"" : "\"%s\"", kFamilyNames[k]);
  std::fprintf(f, "],\n\"families\":[\n");
  for (int i = 0; i < N_ALGOS; i++) family(spots[i], 48, i == N_ALGOS - 1);
  std::fprintf(f, "],\n\"tame\":[\n");
  tame(spots[0], 0.0f, 12, 48, 24, false);
  tame(spots[2], 0.5f, 12, 48, 24, true);
  std::fprintf(f, "]}\n");
  std::fclose(f);
  return 0;
}
