// screentake: what the Teensy's play screen would be holding, for the panel render.
//
// The Teensy firmware (eurorack_modules src/teensy_chaos/main.cpp) keeps the last 96
// (X, Y) points of the voice, one per pass of its main loop, and plots them in the top
// 32 rows of a 128x64 screen through the model's own plot window. This plays one model
// through Voice::setPitch() exactly as the firmware does, at the Teensy's sample rate,
// and prints those points with the labels and the window the firmware would use.
//
//   g++ -O2 -std=c++17 -I include -I tools tools/screentake.cpp src/Registry.cpp -o screentake
//   ./screentake <model> <chaos> <char> <hz> <tame> [loop_ms] [points]
//
// Output: one JSON object. `stepsPerSample` is the voice's, for the load readout.
#include <cstdio>
#include <cstdlib>
#include "chaos_core/Registry.h"
#include "chaos_core/Voice.h"

using namespace chaos_core;

int main(int argc, char** argv) {
  if (argc < 6) { std::fprintf(stderr, "usage: screentake model chaos char hz tame [loop_ms] [points]\n"); return 2; }
  const int   m      = std::atoi(argv[1]);
  const float chaos  = (float)std::atof(argv[2]), charV = (float)std::atof(argv[3]);
  const float hz     = (float)std::atof(argv[4]), tame  = (float)std::atof(argv[5]);
  const float loopMs = argc > 6 ? (float)std::atof(argv[6]) : 4.65f;   // four ADS1115 conversions at 860 SPS
  const int   points = argc > 7 ? std::atoi(argv[7]) : 96;             // TRAIL in the firmware
  const float SR     = 44100.0f;                                       // AUDIO_SAMPLE_RATE_EXACT on a Teensy 4
  if (m < 0 || m >= N_ALGOS) return 2;

  ChaosBase* a = algos[m];
  Voice v; v.setSampleRate(SR); v.setAlgo(a); v.setEnvEnabled(false);
  float l, r;
  for (int i = 0; i < (int)(SR * 3); i++) {            // settle, as the module has by the time anyone looks
    if (i % 128 == 0) v.setPitch(chaos, charV, hz, tame);
    v.render(&l, &r, 1);
  }
  std::printf("{\"model\":%d,\"name\":\"%s\",\"chaosLabel\":\"%s\",\"charLabel\":\"%s\",", m, a->name, a->chaosLabel, a->charLabel);
  std::printf("\"chaos\":%g,\"char\":%g,\"hz\":%g,\"tame\":%g,\"loopMs\":%g,", chaos, charV, hz, tame, loopMs);
  std::printf("\"xMin\":%g,\"xRange\":%g,\"yMin\":%g,\"yRange\":%g,", a->xMin, a->xRange, a->yMin, a->yRange);
  std::printf("\"stepsPerSample\":%g,\"playedHz\":%g,\"points\":[", v.stepsPerSample(),
              v.effectiveDt() * SR * a->naturalFreq(chaos, charV));
  const double per = loopMs * 1e-3 * SR;               // samples between passes of the loop
  double next = 0; long n = 0;
  for (int k = 0; k < points; ) {
    if (n % 128 == 0) v.setPitch(chaos, charV, hz, tame);
    v.render(&l, &r, 1); n++;
    if ((double)n >= next) { std::printf("%s[%g,%g]", k ? "," : "", v.getX(), v.getY()); next += per; k++; }
  }
  std::printf("]}\n");
  return 0;
}
