#pragma once

#include <cstdint>
#include <string>

namespace xtgame {

struct SimConfig {
    std::uint64_t seed = 42;
    int width = 16;
    int height = 12;
    int kingdom_count = 5;
    int turns = 40;
    bool log_decisions = false;
    bool log_events = false;
};

struct CliOptions {
    SimConfig sim;
    int jobs = 1;
    unsigned workers = 1;
    std::string format = "text";  // text | csv
    bool demo = false;
    bool help = false;
};

CliOptions parse_cli(int argc, char** argv);
void print_usage(const char* argv0);

}  // namespace xtgame
