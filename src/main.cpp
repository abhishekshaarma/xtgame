#include "xtgame/analytics.hpp"
#include "xtgame/config.hpp"
#include "xtgame/pool.hpp"
#include "xtgame/simulation.hpp"

#include <iostream>
#include <vector>

int main(int argc, char** argv) {
    xtgame::CliOptions opt = xtgame::parse_cli(argc, argv);
    if (opt.help) {
        xtgame::print_usage(argv[0]);
        return argc > 1 ? 1 : 0;
    }

    std::vector<xtgame::SimConfig> jobs;
    jobs.reserve(static_cast<std::size_t>(opt.jobs));
    for (int i = 0; i < opt.jobs; ++i) {
        xtgame::SimConfig cfg = opt.sim;
        cfg.seed = opt.sim.seed + static_cast<std::uint64_t>(i) * 10007ULL;
        jobs.push_back(cfg);
    }

    if (opt.jobs == 1 && opt.sim.log_decisions) {
        xtgame::Simulation sim(opt.sim);
        std::cout << "XTGame demo  seed=" << opt.sim.seed << "  "
                  << opt.sim.width << "x" << opt.sim.height << "  kingdoms="
                  << opt.sim.kingdom_count << "\n\n";
        std::cout << xtgame::render_map(sim.world());
        for (int t = 0; t < opt.sim.turns; ++t) {
            sim.step();
            if (opt.sim.log_decisions) {
                std::cout << "\n-- turn " << sim.turn() << " --\n";
                std::cout << xtgame::render_decisions(sim.last_decisions(), sim.kingdoms());
            }
        }
        const xtgame::SimResult result = sim.snapshot();
        std::cout << "\n" << xtgame::render_map(sim.world());
        std::cout << "\n" << xtgame::render_report(result);
        if (opt.sim.log_events) {
            std::cout << "events=" << result.events.size() << "\n";
        }
        return result.error.empty() ? 0 : 2;
    }

    const std::vector<xtgame::SimResult> results = xtgame::run_jobs(jobs, opt.workers);
    if (opt.format == "csv") {
        std::cout << xtgame::render_csv(results);
        return 0;
    }

    if (opt.demo || opt.jobs == 1) {
        xtgame::Simulation preview(opt.sim);
        preview.run();
        std::cout << "XTGame  seed=" << opt.sim.seed << "\n\n";
        std::cout << xtgame::render_map(preview.world()) << "\n";
        std::cout << xtgame::render_report(preview.snapshot());
        if (opt.jobs > 1) {
            std::cout << "\n" << xtgame::render_aggregate(xtgame::aggregate(results));
        }
        return 0;
    }

    for (const xtgame::SimResult& r : results) {
        if (!r.error.empty()) {
            std::cerr << "job seed " << r.config.seed << " failed: " << r.error << "\n";
        }
        std::cout << xtgame::render_report(r) << "\n";
    }
    std::cout << xtgame::render_aggregate(xtgame::aggregate(results));
    return 0;
}
