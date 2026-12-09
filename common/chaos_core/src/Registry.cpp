// Storage for the model instances. The panel order is in Registry.h.

#include "chaos_core/Registry.h"
#include "chaos_core/Bank2.h"
#include "chaos_core/SecondTwelve.h"

namespace chaos_core {

    ChaosRossler         algoRossler;
    ChaosVanDerPol       algoVanDerPol;
    ChaosLorenz          algoLorenz;
    ChaosChua            algoChua;
    ChaosDuffing         algoDuffing;
    ChaosCoupledRossler  algoCoupledRossler;

    ChaosPendulum        algoPendulum;
    ChaosUnified         algoUnified;
    ChaosMooreSpiegel    algoMooreSpiegel;
    ChaosBrusselator     algoBrusselator;
    ChaosColpitts        algoColpitts;
    ChaosHindmarshRose   algoHindmarshRose;

    ChaosRikitake        algoRikitake;
    ChaosShimizuMorioka  algoShimizuMorioka;
    ChaosGenesioTesi     algoGenesioTesi;
    ChaosArneodo         algoArneodo;
    ChaosUeda            algoUeda;
    ChaosSprottK         algoSprottK;
    ChaosSprottG         algoSprottG;
    ChaosThomas          algoThomas;
    ChaosDadras          algoDadras;
    ChaosAizawa          algoAizawa;
    ChaosSprottP         algoSprottP;
    ChaosSprottH         algoSprottH;

    ChaosBase* algos[N_ALGOS] = {
        &algoRossler, &algoVanDerPol, &algoLorenz,                  //  0  1  2
        &algoChua, &algoDuffing, &algoCoupledRossler,               //  3  4  5
        &algoPendulum, &algoUnified, &algoMooreSpiegel,             //  6  7  8
        &algoBrusselator, &algoColpitts, &algoHindmarshRose,        //  9 10 11
        &algoRikitake, &algoShimizuMorioka, &algoGenesioTesi,       // 12 13 14
        &algoArneodo, &algoUeda, &algoSprottK,                      // 15 16 17
        &algoSprottG, &algoThomas, &algoDadras,                     // 18 19 20
        &algoAizawa, &algoSprottP, &algoSprottH,                    // 21 22 23
    };

    void scaleStepCaps(float k) {
        if (!(k > 0.0f)) return;   // false for NaN too
        for (ChaosBase* a : algos) a->maxStepsPerSecond *= k;
    }

}  // namespace chaos_core
