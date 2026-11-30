#include "xtgame/config.hpp"

#include <charconv>
#include <cstring>
#include <iostream>
#include <string>

namespace xtgame {
namespace {

bool parse_int(const char* s, int& out) {
    if (!s) {
        return false;
    }
    int v = 0;
    const auto* begin = s;
    const auto* end = s + std::strlen(s);
    auto r = std::from_chars(begin, end, v);
    if (r.ec != std::errc{} || r.ptr != end) {
        return false;
    }
    out = v;
    return true;
}

bool parse_u64(const char* s, std::uint64_t& out) {
    if (!s) {
        return false;
    }
    std::uint64_t v = 0;
    const auto* begin = s;
    const auto* end = s + std::strlen(s);
    auto r = std::from_chars(begin, end, v);
    if (r.ec != std::errc{} || r.ptr != end) {
        return false;
    }
    out = v;
    return true;
}

}  // namespace

void print_usage(const char* argv0) {
    std::cerr
        << "XTGame — deterministic medieval grand-strategy simulation (C++20)\n\n"
        << "Usage: " << (argv0 ? argv0 : "xtgame") << " [options]\n\n"
        << "  --demo                 Recruiter-friendly short run (default if no args)\n"
        << "  --seed N               RNG seed (default 42)\n"
        << "  --turns N              Simulation length (default 40)\n"
        << "  --width N --height N   Axial map size (default 16x12)\n"
        << "  --kingdoms N           Kingdom count, 1-16 (default 5)\n"
        << "  --jobs N               Independent seeded runs (default 1)\n"
        << "  --workers N            Parallel workers for --jobs (default 1)\n"
        << "  --format text|csv      Output format (default text)\n"
        << "  --log                  Print AI decisions each turn\n"
        << "  --events               Print simulation events\n"
        << "  --help                 This message\n";
}

CliOptions parse_cli(int argc, char** argv) {
    CliOptions opt;
    if (argc <= 1) {
        opt.demo = true;
        return opt;
    }
    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        auto need = [&](int& dst) {
            if (i + 1 >= argc || !parse_int(argv[i + 1], dst)) {
                opt.help = true;
                return;
            }
            ++i;
        };
        if (std::strcmp(a, "--help") == 0 || std::strcmp(a, "-h") == 0) {
            opt.help = true;
        } else if (std::strcmp(a, "--demo") == 0) {
            opt.demo = true;
        } else if (std::strcmp(a, "--seed") == 0) {
            if (i + 1 >= argc || !parse_u64(argv[i + 1], opt.sim.seed)) {
                opt.help = true;
            } else {
                ++i;
            }
        } else if (std::strcmp(a, "--turns") == 0) {
            need(opt.sim.turns);
        } else if (std::strcmp(a, "--width") == 0) {
            need(opt.sim.width);
        } else if (std::strcmp(a, "--height") == 0) {
            need(opt.sim.height);
        } else if (std::strcmp(a, "--kingdoms") == 0) {
            need(opt.sim.kingdom_count);
        } else if (std::strcmp(a, "--jobs") == 0) {
            need(opt.jobs);
        } else if (std::strcmp(a, "--workers") == 0) {
            int w = 1;
            need(w);
            opt.workers = w < 1 ? 1u : static_cast<unsigned>(w);
        } else if (std::strcmp(a, "--format") == 0) {
            if (i + 1 >= argc) {
                opt.help = true;
            } else {
                opt.format = argv[++i];
            }
        } else if (std::strcmp(a, "--log") == 0) {
            opt.sim.log_decisions = true;
        } else if (std::strcmp(a, "--events") == 0) {
            opt.sim.log_events = true;
        } else {
            opt.help = true;
        }
    }
    if (opt.jobs < 1) {
        opt.jobs = 1;
    }
    if (opt.demo) {
        if (opt.sim.turns == 40 && opt.sim.width == 16) {
            opt.sim.turns = 24;
            opt.sim.width = 16;
            opt.sim.height = 10;
            opt.sim.kingdom_count = 5;
        }
    }
    return opt;
}

}  // namespace xtgame
