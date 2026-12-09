#pragma once
// The shipping models. Defined once in Registry.cpp so every platform plays the
// same set without redeclaring the instances.
//
// A model's index in algos[] is its identity: host tools, pitch tables and the
// docs refer to it. So the order never changes and new models are appended: the
// first twelve (Attractors.h, Bank2.h), then the second twelve of 2026-12-08
// (SecondTwelve.h). What the panel shows is a separate table, kPanel.

#include <stdint.h>
#include "chaos_core/Attractors.h"

namespace chaos_core {

// The first twelve's pitch tables are in two files of six, and each later set
// has a file of its own, so measuring one set never touches another's:
// pitchmap --emit writes PitchTables.h (models 0-5), --emit-bank2
// PitchTablesBank2.h (6-11), --emit-second PitchTablesSecondTwelve.h (12-23).
constexpr uint8_t kBankSize = 6;
constexpr uint8_t N_ALGOS   = 24;
extern ChaosBase* algos[N_ALGOS];

// Panel order: two lists of twelve, one to a button (docs/SECRET.md, section 3).
// PITCHED holds the models that keep a pitch (coherent and forced), WILD the
// ones that switch lobes or burst. A slot is a colour, the same twelve on both
// lists, and the first twelve keep the slot and colour they had in v1.1.0.
constexpr uint8_t kLists    = 2;
constexpr uint8_t kListSize = 12;
enum : uint8_t { LIST_PITCHED = 0, LIST_WILD = 1 };
// Slot by slot, the colour each shares on the panel (Secret's kSlotColors):
//   orange, yellow, blue, magenta, green, white,
//   red, cyan, violet, lime, pink, teal
constexpr uint8_t kPanel[kLists][kListSize] = {   // -> index into algos[]
    // PITCHED: Rossler, Van der Pol, Sprott K, Ueda, Duffing, Coupled Rossler,
    //          Pendulum, Aizawa, Moore-Spiegel, Brusselator, Colpitts, Thomas
    { 0,  1, 17, 16,  4,  5,   6, 21,  8,  9, 10, 19},
    // WILD:    Genesio-Tesi, Sprott P, Lorenz, Chua, Sprott G, Shimizu-Morioka,
    //          Rikitake, Lorenz-Lu-Chen, Arneodo, Dadras, Sprott H, Hindmarsh-Rose
    {14, 22,  2,  3, 18, 13,  12,  7, 15, 20, 23, 11},
};

// The same twenty-four as four families of six, by how each one's shape makes its
// wave (docs/SECRET.md, section 3): the banks of a platform with a screen to name
// them on. LOOPS and DRIVEN together are the PITCHED list, BUTTERFLIES and WILD the
// WILD list.
constexpr uint8_t kFamilies   = 4;
constexpr uint8_t kFamilySize = 6;
constexpr uint8_t kFamily[kFamilies][kFamilySize] = {   // -> index into algos[]
    // Rossler, Coupled Rossler, Sprott K, Colpitts, Van der Pol, Moore-Spiegel
    { 0,  5, 17, 10,  1,  8},
    // Duffing, Ueda, Pendulum, Brusselator, Aizawa, Thomas
    { 4, 16,  6,  9, 21, 19},
    // Lorenz, Lorenz-Lu-Chen, Shimizu-Morioka, Rikitake, Chua, Arneodo
    { 2,  7, 13, 12,  3, 15},
    // Genesio-Tesi, Sprott P, Sprott G, Sprott H, Dadras, Hindmarsh-Rose
    {14, 22, 18, 23, 20, 11},
};
constexpr const char* kFamilyNames[kFamilies] = {"LOOPS", "DRIVEN", "BUTTERFLIES", "WILD"};

// A step cap (maxStepsPerSecond) is a share of one chip's audio block. The caps in
// the model files put a model's worst block at about 65% of the Alchemy Lab's, at
// 480 MHz. A platform that can spend more, or has a faster chip, calls this once at
// start-up, before any audio runs: every cap times k, so every top note times k.
// Load is close to proportional to steps, so 65% x k is the share to expect; check
// it with the platform's bench build.
void scaleStepCaps(float k);

}  // namespace chaos_core
