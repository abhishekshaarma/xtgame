#pragma once

#include "xtgame/action.hpp"
#include "xtgame/config.hpp"
#include "xtgame/diplomacy.hpp"
#include "xtgame/hash.hpp"
#include "xtgame/kingdom.hpp"
#include "xtgame/rng.hpp"
#include "xtgame/world.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace xtgame {

struct KingdomSnapshot {
    KingdomId id = kUnowned;
    std::string name;
    Strategy strategy = Strategy::Balanced;
    std::int32_t gold = 0;
    std::int32_t intelligence = 0;
    std::int32_t control = 0;
    std::int32_t food = 0;
    std::int32_t population = 0;
    std::int32_t military = 0;
    std::int32_t territory = 0;
    bool alive = false;
};

struct SimResult {
    SimConfig config;
    std::uint64_t state_hash = 0;
    int turns_run = 0;
    std::vector<KingdomSnapshot> kingdoms;
    std::vector<Event> events;
    std::vector<Decision> last_decisions;
    std::string error;
};

class Simulation {
public:
    explicit Simulation(SimConfig cfg);

    void run();
    void step();

    const World& world() const { return world_; }
    const std::vector<Kingdom>& kingdoms() const { return kingdoms_; }
    const StanceMatrix& stances() const { return stances_; }
    Turn turn() const { return turn_; }
    const std::vector<Event>& events() const { return events_; }
    const std::vector<Decision>& last_decisions() const { return last_decisions_; }
    const SimConfig& config() const { return cfg_; }

    std::uint64_t state_hash() const;
    SimResult snapshot() const;
    bool invariants_hold() const;

private:
    void place_kingdoms();
    void refresh_territory();
    void resolve_actions(std::vector<Action> actions);
    Kingdom* mutable_kingdom(KingdomId id);

    SimConfig cfg_;
    Rng rng_;
    World world_;
    std::vector<Kingdom> kingdoms_;
    StanceMatrix stances_;
    Turn turn_ = 0;
    std::vector<Event> events_;
    std::vector<Decision> last_decisions_;
};

std::string render_map(const World& world);
std::string render_report(const SimResult& result);

}  // namespace xtgame
