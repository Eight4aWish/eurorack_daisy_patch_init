// Storage for the candidates in reserve (include/chaos_core/Candidates.h). Host
// tools only: the firmware builds src/Registry.cpp and nothing here.

#include "chaos_core/Candidates.h"

// Measured pitch tables, once tools/pitchmap.cpp --emit-candidates has written
// them. Until then every candidate falls back to fNatDefault, which is enough
// to measure with but not to play in tune.
#if __has_include("chaos_core/PitchTablesCandidates.h")
#include "chaos_core/PitchTablesCandidates.h"
#define CHAOS_HAVE_CANDIDATE_TABLES 1
#endif

namespace chaos_core {

    CandRikitake        candRikitake;
    CandShimizuMorioka  candShimizuMorioka;
    CandGenesioTesi     candGenesioTesi;
    // The second twelve's candidates (2026-12-08), models 15-26 in the tools.
    CandArneodo             candArneodo;
    CandSprottJerk          candSprottJerk;
    CandUeda                candUeda;
    CandSprottK             candSprottK;
    CandSprottG             candSprottG;
    CandHalvorsen           candHalvorsen;
    CandThomas              candThomas;
    CandDadras              candDadras;
    CandRabinovichFabrikant candRabinovichFabrikant;
    CandAizawa              candAizawa;
    CandSprottP             candSprottP;
    CandSprottH             candSprottH;

    ChaosBase* candidates[N_CANDIDATES] = {
        &candRikitake, &candShimizuMorioka, &candGenesioTesi,
        &candArneodo, &candSprottJerk, &candUeda, &candSprottK, &candSprottG,
        &candHalvorsen, &candThomas, &candDadras, &candRabinovichFabrikant,
        &candAizawa, &candSprottP, &candSprottH,
    };

#ifdef CHAOS_HAVE_CANDIDATE_TABLES
    // Bound after construction, in definition order: the instances above are
    // constructed before this object in the same translation unit.
    static struct BindTables {
        BindTables() {
            candRikitake.pitchGrid       = &kPitchGrid_RIKITAKE;
            candShimizuMorioka.pitchGrid = &kPitchGrid_SHIMIZU_MORIOKA;
            candGenesioTesi.pitchGrid    = &kPitchGrid_GENESIO_TESI;
            candArneodo.pitchGrid             = &kPitchGrid_ARNEODO;
            candSprottJerk.pitchGrid          = &kPitchGrid_SPROTT_JERK;
            candUeda.pitchGrid                = &kPitchGrid_UEDA;
            candSprottK.pitchGrid             = &kPitchGrid_SPROTT_K;
            candSprottG.pitchGrid             = &kPitchGrid_SPROTT_G;
            candHalvorsen.pitchGrid           = &kPitchGrid_HALVORSEN;
            candThomas.pitchGrid              = &kPitchGrid_THOMAS;
            candDadras.pitchGrid              = &kPitchGrid_DADRAS;
            candRabinovichFabrikant.pitchGrid = &kPitchGrid_RABINOVICH_FABRIKANT;
            candAizawa.pitchGrid              = &kPitchGrid_AIZAWA;
            candSprottP.pitchGrid             = &kPitchGrid_SPROTT_P;
            candSprottH.pitchGrid             = &kPitchGrid_SPROTT_H;
        }
    } bindTables_;
#endif

}  // namespace chaos_core
