#pragma once

#include "xtgame/config.hpp"
#include "xtgame/simulation.hpp"

#include <vector>

namespace xtgame {

// Runs independent simulations. Each job owns its own Simulation; workers never
// share mutable world state. Result order matches the input job list, not
// completion order, so aggregation is reproducible.
std::vector<SimResult> run_jobs(const std::vector<SimConfig>& jobs, unsigned worker_count);

}  // namespace xtgame
