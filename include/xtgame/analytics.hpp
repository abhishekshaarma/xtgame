#pragma once

#include "xtgame/simulation.hpp"

#include <string>
#include <vector>

namespace xtgame {

struct StrategyStats {
    Strategy strategy = Strategy::Balanced;
    int samples = 0;
    double mean_territory = 0;
    double mean_population = 0;
    double mean_gold = 0;
    int wins = 0;
};

struct AggregateReport {
    int runs = 0;
    std::vector<SimResult> results;
    std::vector<StrategyStats> by_strategy;
};

AggregateReport aggregate(const std::vector<SimResult>& results);
std::string render_aggregate(const AggregateReport& report);
std::string render_csv(const std::vector<SimResult>& results);
std::string render_decisions(const std::vector<Decision>& decisions, const std::vector<Kingdom>& kingdoms);

}  // namespace xtgame
