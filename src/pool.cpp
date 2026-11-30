#include "xtgame/pool.hpp"

#include <algorithm>
#include <atomic>
#include <exception>
#include <thread>
#include <vector>

namespace xtgame {

std::vector<SimResult> run_jobs(const std::vector<SimConfig>& jobs, unsigned worker_count) {
    std::vector<SimResult> results(jobs.size());
    if (jobs.empty()) {
        return results;
    }

    unsigned n = worker_count;
    if (n == 0) {
        n = 1;
    }
    const unsigned hw = std::max(1u, std::thread::hardware_concurrency());
    if (n > hw) {
        n = hw;
    }
    if (n > jobs.size()) {
        n = static_cast<unsigned>(jobs.size());
    }

    std::atomic<std::size_t> next{0};
    auto worker = [&]() {
        while (true) {
            const std::size_t i = next.fetch_add(1, std::memory_order_relaxed);
            if (i >= jobs.size()) {
                break;
            }
            try {
                Simulation sim(jobs[i]);
                sim.run();
                results[i] = sim.snapshot();
            } catch (const std::exception& ex) {
                results[i].config = jobs[i];
                results[i].error = ex.what();
            } catch (...) {
                results[i].config = jobs[i];
                results[i].error = "unknown error";
            }
        }
    };

    std::vector<std::thread> threads;
    threads.reserve(n);
    for (unsigned i = 0; i < n; ++i) {
        threads.emplace_back(worker);
    }
    for (std::thread& t : threads) {
        t.join();
    }
    return results;
}

}  // namespace xtgame
