#include "xtgame/action.hpp"
#include "xtgame/ai.hpp"
#include "xtgame/economy.hpp"
#include "xtgame/hex.hpp"
#include "xtgame/pool.hpp"
#include "xtgame/rng.hpp"
#include "xtgame/simulation.hpp"
#include "xtgame/world.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

namespace {

int g_failed = 0;
int g_passed = 0;

void expect(bool cond, const char* name) {
    if (cond) {
        ++g_passed;
        std::cout << "  ok  " << name << "\n";
    } else {
        ++g_failed;
        std::cout << "  FAIL " << name << "\n";
    }
}

void test_hex() {
    std::cout << "hex\n";
    using xtgame::Hex;
    using xtgame::hex_distance;
    using xtgame::hex_neighbor;
    using xtgame::hex_neighbors;
    expect(hex_distance(Hex{0, 0}, Hex{0, 0}) == 0, "distance identity");
    expect(hex_distance(Hex{0, 0}, Hex{1, 0}) == 1, "distance east");
    expect(hex_distance(Hex{0, 0}, Hex{1, -1}) == 1, "distance northeast");
    expect(hex_distance(Hex{2, -1}, Hex{-1, 2}) == 3, "distance cube");
    expect(hex_distance(Hex{0, 0}, Hex{3, -2}) == 3, "distance 3");
    Hex sum = Hex{1, 0} + Hex{0, 1};
    expect(sum.q == 1 && sum.r == 1, "addition");
    expect(hex_neighbor(Hex{0, 0}, 0) == Hex{1, 0}, "neighbor 0");
    int adj = 0;
    for (Hex n : hex_neighbors(Hex{2, 2})) {
        if (hex_distance(Hex{2, 2}, n) == 1) {
            ++adj;
        }
    }
    expect(adj == 6, "six neighbors at distance 1");
}

void test_map() {
    std::cout << "map\n";
    xtgame::Rng rng(7);
    xtgame::World w(12, 8);
    w.generate(rng);
    expect(w.valid(), "generated map valid");
    expect(w.in_bounds(xtgame::Hex{0, 0}), "origin in bounds");
    expect(!w.in_bounds(xtgame::Hex{-1, 0}), "negative out of bounds");
    expect(!w.in_bounds(xtgame::Hex{12, 0}), "width exclusive");
    expect(!w.in_bounds(xtgame::Hex{0, 8}), "height exclusive");
    expect(w.neighbors_in_bounds(xtgame::Hex{0, 0}).size() < 6, "corner has fewer neighbors");
    expect(w.index_of(w.hex_at(17)) == 17, "index roundtrip");

    xtgame::Rng rng2(7);
    xtgame::World w2(12, 8);
    w2.generate(rng2);
    bool same = true;
    for (int i = 0; i < w.tile_count(); ++i) {
        if (w.at_index(i).terrain != w2.at_index(i).terrain) {
            same = false;
        }
    }
    expect(same, "map generation reproducible");
}

void test_rng() {
    std::cout << "rng\n";
    xtgame::Rng a(12345);
    xtgame::Rng b(12345);
    bool same = true;
    for (int i = 0; i < 1000; ++i) {
        if (a.next_u32() != b.next_u32()) {
            same = false;
        }
    }
    expect(same, "pcg sequence matches for same seed");
    xtgame::Rng c(1);
    xtgame::Rng d(2);
    expect(c.next_u32() != d.next_u32(), "different seeds diverge");
    xtgame::Rng e(99);
    bool in_range = true;
    for (int i = 0; i < 200; ++i) {
        const std::uint32_t v = e.next_bounded(7);
        if (v >= 7) {
            in_range = false;
        }
    }
    expect(in_range, "bounded values in [0,n)");
}

void test_economy() {
    std::cout << "economy\n";
    expect(xtgame::food_upkeep(0) == 0, "no pop no food");
    expect(xtgame::food_upkeep(10) == 1, "10 pop -> 1 food");
    expect(xtgame::food_upkeep(11) == 2, "11 pop -> 2 food");
    expect(xtgame::army_gold_upkeep(5) == 1, "army upkeep");
    expect(xtgame::population_capacity(3) == 240, "capacity");
    xtgame::Tile farm;
    farm.terrain = xtgame::Terrain::Farmland;
    farm.development = 2;
    const xtgame::Yield y = xtgame::tile_yield(farm);
    expect(y.food == 8 * 150 / 100, "farmland development multiplier");

    xtgame::World w(4, 4);
    for (int i = 0; i < w.tile_count(); ++i) {
        w.at_index(i).terrain = xtgame::Terrain::Plains;
        w.at_index(i).owner = 0;
    }
    xtgame::Kingdom k;
    k.id = 0;
    k.alive = true;
    k.population = 100;
    k.territory = 16;
    k.stock.food = 0;
    k.stock.gold = 0;
    k.military = 0;
    const xtgame::EconomyTick tick = xtgame::apply_economy(k, w);
    expect(tick.food_produced == 4 * 16, "plains food production");
    expect(k.population > 100, "surplus grows population");
}

void test_actions_and_sim() {
    std::cout << "actions/sim\n";
    xtgame::SimConfig cfg;
    cfg.seed = 42;
    cfg.width = 10;
    cfg.height = 8;
    cfg.kingdom_count = 4;
    cfg.turns = 20;
    xtgame::Simulation a(cfg);
    xtgame::Simulation b(cfg);
    expect(a.state_hash() == b.state_hash(), "initial hash matches");
    a.run();
    b.run();
    expect(a.state_hash() == b.state_hash(), "full run hash matches");
    expect(a.invariants_hold(), "invariants after run A");
    expect(b.invariants_hold(), "invariants after run B");

    xtgame::Simulation c(cfg);
    for (int i = 0; i < 5; ++i) {
        c.step();
    }
    expect(c.invariants_hold(), "invariants mid-run");
    expect(c.turn() == 5, "turn advances");

    xtgame::Action bad;
    bad.type = xtgame::ActionType::Expand;
    bad.actor = 0;
    bad.target = xtgame::Hex{-1, -1};
    expect(xtgame::validate_action(bad, a.world(), a.kingdoms(), a.stances()) ==
               xtgame::ActionStatus::Rejected,
           "out of bounds expand rejected");

    bool any_owned = false;
    for (int i = 0; i < a.world().tile_count(); ++i) {
        if (a.world().at_index(i).owner >= 0) {
            any_owned = true;
        }
    }
    expect(any_owned, "territory exists after simulation");

    xtgame::SimView view{&c.world(), &c.kingdoms(), &c.stances(), c.turn()};
    const auto decisions = xtgame::propose_actions(view, 0);
    bool valid_ai = true;
    for (const xtgame::Decision& d : decisions) {
        if (xtgame::validate_action(d.action, c.world(), c.kingdoms(), c.stances()) !=
            xtgame::ActionStatus::Ok) {
            valid_ai = false;
        }
    }
    expect(valid_ai, "AI only proposes valid actions");
}

void test_parallel() {
    std::cout << "parallel\n";
    std::vector<xtgame::SimConfig> jobs(4);
    for (int i = 0; i < 4; ++i) {
        jobs[static_cast<std::size_t>(i)].seed = 1000ULL + static_cast<std::uint64_t>(i);
        jobs[static_cast<std::size_t>(i)].width = 8;
        jobs[static_cast<std::size_t>(i)].height = 8;
        jobs[static_cast<std::size_t>(i)].kingdom_count = 3;
        jobs[static_cast<std::size_t>(i)].turns = 12;
    }
    const auto serial = xtgame::run_jobs(jobs, 1);
    const auto parallel = xtgame::run_jobs(jobs, 4);
    bool match = serial.size() == parallel.size();
    for (std::size_t i = 0; i < serial.size(); ++i) {
        if (serial[i].state_hash != parallel[i].state_hash) {
            match = false;
        }
        if (!serial[i].error.empty() || !parallel[i].error.empty()) {
            match = false;
        }
    }
    expect(match, "serial and parallel hashes match per seed");
}

}  // namespace

int main() {
    std::cout << "XTGame tests\n";
    test_hex();
    test_map();
    test_rng();
    test_economy();
    test_actions_and_sim();
    test_parallel();
    std::cout << g_passed << " passed, " << g_failed << " failed\n";
    return g_failed == 0 ? 0 : 1;
}
