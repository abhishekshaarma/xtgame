#include "xtgame/pool.hpp"
#include "xtgame/simulation.hpp"

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {

struct Scenario {
    const char* name;
    xtgame::SimConfig cfg;
    int jobs;
};

double ms_since(std::chrono::steady_clock::time_point t0) {
    const auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

void run_scenario(const Scenario& sc, unsigned workers) {
    std::vector<xtgame::SimConfig> jobs(static_cast<std::size_t>(sc.jobs));
    for (int i = 0; i < sc.jobs; ++i) {
        jobs[static_cast<std::size_t>(i)] = sc.cfg;
        jobs[static_cast<std::size_t>(i)].seed = sc.cfg.seed + static_cast<std::uint64_t>(i) * 17ULL;
    }

    const auto t0 = std::chrono::steady_clock::now();
    const auto results = xtgame::run_jobs(jobs, workers);
    const double ms = ms_since(t0);

    std::int64_t kingdom_turns = 0;
    int turns = 0;
    for (const xtgame::SimResult& r : results) {
        turns += r.turns_run;
        kingdom_turns += static_cast<std::int64_t>(r.turns_run) * static_cast<std::int64_t>(r.kingdoms.size());
    }
    const double sec = ms / 1000.0;
    const double tps = sec > 0.0 ? static_cast<double>(turns) / sec : 0.0;
    const double kps = sec > 0.0 ? static_cast<double>(kingdom_turns) / sec : 0.0;
    const double ms_per_turn = turns > 0 ? ms / static_cast<double>(turns) : 0.0;

    std::cout << std::left << std::setw(16) << sc.name << std::setw(10) << workers << std::setw(8)
              << sc.jobs << std::setw(12) << std::fixed << std::setprecision(1) << ms << std::setw(12)
              << std::setprecision(1) << tps << std::setw(14) << kps << std::setprecision(3) << ms_per_turn
              << "\n";
}

}  // namespace

int main() {
    std::cout << "XTGame benchmarks (steady_clock). Values are measured, not estimates.\n";
    std::cout << std::left << std::setw(16) << "scenario" << std::setw(10) << "workers" << std::setw(8)
              << "jobs" << std::setw(12) << "ms" << std::setw(12) << "turns/s" << std::setw(14)
              << "kingdom-turns/s"
              << "ms/turn\n";

    xtgame::SimConfig small;
    small.seed = 1;
    small.width = 12;
    small.height = 12;
    small.kingdom_count = 4;
    small.turns = 40;

    xtgame::SimConfig medium;
    medium.seed = 2;
    medium.width = 24;
    medium.height = 20;
    medium.kingdom_count = 8;
    medium.turns = 40;

    xtgame::SimConfig large;
    large.seed = 3;
    large.width = 36;
    large.height = 28;
    large.kingdom_count = 12;
    large.turns = 30;

    const Scenario scenarios[] = {
        {"small", small, 1},
        {"medium", medium, 1},
        {"large", large, 1},
        {"batch-x8", small, 8},
    };

    run_scenario(scenarios[0], 1);
    run_scenario(scenarios[1], 1);
    run_scenario(scenarios[2], 1);
    run_scenario(scenarios[3], 1);
    run_scenario(scenarios[3], 4);
    return 0;
}
