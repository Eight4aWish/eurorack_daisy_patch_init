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

    // Models 24-26 in the tools, after the twenty-four that ship.
    CandSprottJerk          candSprottJerk;
    CandHalvorsen           candHalvorsen;
    CandRabinovichFabrikant candRabinovichFabrikant;

    ChaosBase* candidates[N_CANDIDATES] = {
        &candSprottJerk, &candHalvorsen, &candRabinovichFabrikant,
    };

#ifdef CHAOS_HAVE_CANDIDATE_TABLES
    // Bound after construction, in definition order: the instances above are
    // constructed before this object in the same translation unit.
    static struct BindTables {
        BindTables() {
            candSprottJerk.pitchGrid          = &kPitchGrid_SPROTT_JERK;
            candHalvorsen.pitchGrid           = &kPitchGrid_HALVORSEN;
            candRabinovichFabrikant.pitchGrid = &kPitchGrid_RABINOVICH_FABRIKANT;
        }
    } bindTables_;
#endif

}  // namespace chaos_core
