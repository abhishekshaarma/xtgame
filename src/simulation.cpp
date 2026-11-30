#include "xtgame/simulation.hpp"

#include "xtgame/ai.hpp"
#include "xtgame/economy.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <utility>

namespace xtgame {
namespace {

Kingdom* find_mut(std::vector<Kingdom>& ks, KingdomId id) {
    for (Kingdom& k : ks) {
        if (k.id == id) {
            return &k;
        }
    }
    return nullptr;
}

const Kingdom* find_const(const std::vector<Kingdom>& ks, KingdomId id) {
    for (const Kingdom& k : ks) {
        if (k.id == id) {
            return &k;
        }
    }
    return nullptr;
}

int battle_score(const Kingdom& k, const Tile& tile, Rng& rng) {
    return k.power() + static_cast<int>(tile.control) / 4 + static_cast<int>(rng.next_bounded(5));
}

}  // namespace

Simulation::Simulation(SimConfig cfg) : cfg_(std::move(cfg)), rng_(cfg_.seed) {
    if (cfg_.width < 4) {
        cfg_.width = 4;
    }
    if (cfg_.height < 4) {
        cfg_.height = 4;
    }
    if (cfg_.kingdom_count < 1) {
        cfg_.kingdom_count = 1;
    }
    if (cfg_.kingdom_count > kMaxKingdoms) {
        cfg_.kingdom_count = kMaxKingdoms;
    }
    if (cfg_.turns < 0) {
        cfg_.turns = 0;
    }

    world_ = World(cfg_.width, cfg_.height);
    world_.generate(rng_);
    stances_ = StanceMatrix(cfg_.kingdom_count);
    place_kingdoms();
    refresh_territory();
}

void Simulation::place_kingdoms() {
    std::vector<Hex> land;
    land.reserve(static_cast<std::size_t>(world_.tile_count()));
    for (int i = 0; i < world_.tile_count(); ++i) {
        const Hex h = world_.hex_at(i);
        if (world_.can_settle(h)) {
            land.push_back(h);
        }
    }
    std::sort(land.begin(), land.end());

    const int want = cfg_.kingdom_count;
    std::vector<Hex> capitals;
    const int min_dist = std::max(2, std::min(cfg_.width, cfg_.height) / 4);

    std::vector<Hex> pool = land;
    while (static_cast<int>(capitals.size()) < want && !pool.empty()) {
        const std::size_t pick = rng_.next_bounded(static_cast<std::uint32_t>(pool.size()));
        const Hex cand = pool[pick];
        pool.erase(pool.begin() + static_cast<std::ptrdiff_t>(pick));
        bool ok = true;
        for (Hex c : capitals) {
            if (hex_distance(c, cand) < min_dist) {
                ok = false;
                break;
            }
        }
        if (ok) {
            capitals.push_back(cand);
        }
    }

    // Fallback: fill remaining from leftover land regardless of distance.
    if (static_cast<int>(capitals.size()) < want) {
        for (Hex h : land) {
            if (static_cast<int>(capitals.size()) >= want) {
                break;
            }
            bool used = false;
            for (Hex c : capitals) {
                if (c == h) {
                    used = true;
                    break;
                }
            }
            if (!used) {
                capitals.push_back(h);
            }
        }
    }

    cfg_.kingdom_count = static_cast<int>(capitals.size());
    stances_ = StanceMatrix(cfg_.kingdom_count);
    kingdoms_.clear();
    kingdoms_.reserve(static_cast<std::size_t>(cfg_.kingdom_count));

    for (int i = 0; i < cfg_.kingdom_count; ++i) {
        Kingdom k;
        k.id = static_cast<KingdomId>(i);
        k.name = std::string(kingdom_name_at(i));
        k.strategy = strategy_for_index(i);
        k.capital = capitals[static_cast<std::size_t>(i)];
        k.stock.gold = 80;
        k.stock.intelligence = 10;
        k.stock.control = 50;
        k.stock.food = 40;
        k.population = 120;
        k.military = 12;
        k.alive = true;
        Tile& tile = world_.at(k.capital);
        tile.owner = k.id;
        tile.control = 40;
        kingdoms_.push_back(std::move(k));
    }
}

void Simulation::refresh_territory() {
    for (Kingdom& k : kingdoms_) {
        k.territory = world_.count_owned(k.id);
        if (k.territory == 0 || k.population <= 0) {
            k.alive = false;
            k.military = 0;
        }
    }
}

Kingdom* Simulation::mutable_kingdom(KingdomId id) { return find_mut(kingdoms_, id); }

void Simulation::resolve_actions(std::vector<Action> actions) {
    std::sort(actions.begin(), actions.end());

    // Diplomacy first so later expands see updated war flags.
    for (const Action& a : actions) {
        if (a.type != ActionType::DeclareWar && a.type != ActionType::OfferPeace) {
            continue;
        }
        if (validate_action(a, world_, kingdoms_, stances_) != ActionStatus::Ok) {
            events_.push_back(Event{turn_, EventKind::InvalidAction, a.actor, a.other, a.target, 0});
            continue;
        }
        if (a.type == ActionType::DeclareWar) {
            stances_.set(a.actor, a.other, Stance::War);
            events_.push_back(Event{turn_, EventKind::WarDeclared, a.actor, a.other, a.target, 0});
        } else {
            stances_.set(a.actor, a.other, Stance::Peace);
            events_.push_back(Event{turn_, EventKind::PeaceMade, a.actor, a.other, a.target, 0});
        }
    }

    struct Claim {
        KingdomId id;
        int score;
    };
    std::vector<std::vector<Claim>> claims(static_cast<std::size_t>(world_.tile_count()));

    for (const Action& a : actions) {
        if (a.type == ActionType::DeclareWar || a.type == ActionType::OfferPeace) {
            continue;
        }
        if (validate_action(a, world_, kingdoms_, stances_) != ActionStatus::Ok) {
            events_.push_back(Event{turn_, EventKind::InvalidAction, a.actor, a.other, a.target, 0});
            continue;
        }
        Kingdom* k = mutable_kingdom(a.actor);
        if (!k) {
            continue;
        }

        switch (a.type) {
        case ActionType::Expand: {
            k->stock.gold -= kExpandGoldCost;
            const int idx = world_.index_of(a.target);
            const int score = battle_score(*k, world_.at(a.target), rng_);
            claims[static_cast<std::size_t>(idx)].push_back(Claim{k->id, score});
            break;
        }
        case ActionType::Develop:
            k->stock.gold -= kDevelopGoldCost;
            world_.at(a.target).development =
                static_cast<std::uint8_t>(world_.at(a.target).development + 1);
            events_.push_back(Event{turn_, EventKind::Develop, k->id, kUnowned, a.target,
                                    world_.at(a.target).development});
            break;
        case ActionType::RaiseArmy:
            k->stock.gold -= kRaiseArmyGoldCost;
            k->military += kRaiseArmyGain;
            events_.push_back(Event{turn_, EventKind::RaiseArmy, k->id, kUnowned, a.target, k->military});
            break;
        case ActionType::HarvestIntel:
            k->stock.gold -= kIntelGoldCost;
            k->stock.intelligence += kIntelGain;
            events_.push_back(
                Event{turn_, EventKind::HarvestIntel, k->id, kUnowned, a.target, k->stock.intelligence});
            break;
        case ActionType::Fortify:
            k->stock.gold -= kFortifyGoldCost;
            {
                std::uint8_t& c = world_.at(a.target).control;
                const int next = static_cast<int>(c) + 12;
                c = static_cast<std::uint8_t>(next > 100 ? 100 : next);
                k->stock.control += 2;
                if (k->stock.control > 100) {
                    k->stock.control = 100;
                }
                events_.push_back(Event{turn_, EventKind::Fortify, k->id, kUnowned, a.target, c});
            }
            break;
        default:
            break;
        }
    }

    for (int i = 0; i < world_.tile_count(); ++i) {
        auto& cs = claims[static_cast<std::size_t>(i)];
        if (cs.empty()) {
            continue;
        }
        std::sort(cs.begin(), cs.end(), [](const Claim& a, const Claim& b) {
            if (a.score != b.score) {
                return a.score > b.score;
            }
            return a.id < b.id;
        });
        const Hex h = world_.hex_at(i);
        Tile& tile = world_.at_index(i);
        const KingdomId winner = cs.front().id;
        Kingdom* wk = mutable_kingdom(winner);
        if (!wk) {
            continue;
        }
        if (tile.owner == kUnowned) {
            tile.owner = winner;
            tile.control = static_cast<std::uint8_t>(std::min(40, 20 + wk->stock.control / 5));
            events_.push_back(Event{turn_, EventKind::Expand, winner, kUnowned, h, cs.front().score});
        } else if (tile.owner != winner) {
            Kingdom* def = mutable_kingdom(tile.owner);
            const int def_score = def ? battle_score(*def, tile, rng_) : 0;
            events_.push_back(Event{turn_, EventKind::Battle, winner, tile.owner, h, cs.front().score - def_score});
            if (cs.front().score > def_score) {
                const KingdomId loser = tile.owner;
                tile.owner = winner;
                tile.control = 25;
                if (tile.development > 0) {
                    tile.development = static_cast<std::uint8_t>(tile.development - 1);
                }
                if (def) {
                    def->military = std::max(0, def->military - 3);
                }
                wk->military = std::max(0, wk->military - 1);
                events_.push_back(Event{turn_, EventKind::Conquest, winner, loser, h, 1});
            } else {
                events_.push_back(Event{turn_, EventKind::ExpandFail, winner, tile.owner, h, 0});
            }
        }
    }

    refresh_territory();
    for (Kingdom& k : kingdoms_) {
        if (!k.alive) {
            for (int i = 0; i < world_.tile_count(); ++i) {
                if (world_.at_index(i).owner == k.id) {
                    world_.at_index(i).owner = kUnowned;
                }
            }
        }
    }
    refresh_territory();
}

void Simulation::step() {
    last_decisions_.clear();
    SimView view{&world_, &kingdoms_, &stances_, turn_};
    std::vector<Action> actions;
    for (const Kingdom& k : kingdoms_) {
        if (!k.alive) {
            continue;
        }
        const std::vector<Decision> ds = propose_actions(view, k.id);
        for (const Decision& d : ds) {
            last_decisions_.push_back(d);
            actions.push_back(d.action);
        }
    }
    resolve_actions(std::move(actions));

    for (Kingdom& k : kingdoms_) {
        const EconomyTick tick = apply_economy(k, world_);
        if (tick.famine) {
            events_.push_back(Event{turn_, EventKind::Famine, k.id, kUnowned, k.capital, tick.pop_delta});
        } else if (tick.pop_delta > 0) {
            events_.push_back(Event{turn_, EventKind::Growth, k.id, kUnowned, k.capital, tick.pop_delta});
        }
    }
    refresh_territory();
    ++turn_;
}

void Simulation::run() {
    while (turn_ < cfg_.turns) {
        step();
    }
}

std::uint64_t Simulation::state_hash() const {
    StateHash h;
    h.mix_u64(cfg_.seed);
    h.mix_i32(cfg_.width);
    h.mix_i32(cfg_.height);
    h.mix_i32(turn_);
    h.mix_i32(world_.width());
    h.mix_i32(world_.height());
    for (int i = 0; i < world_.tile_count(); ++i) {
        const Tile& t = world_.at_index(i);
        h.mix_u8(static_cast<std::uint8_t>(t.terrain));
        h.mix_i16(t.owner);
        h.mix_u8(t.development);
        h.mix_u8(t.control);
    }
    for (const Kingdom& k : kingdoms_) {
        h.mix_i16(k.id);
        h.mix_u8(static_cast<std::uint8_t>(k.strategy));
        h.mix_i16(k.capital.q);
        h.mix_i16(k.capital.r);
        h.mix_i32(k.stock.gold);
        h.mix_i32(k.stock.intelligence);
        h.mix_i32(k.stock.control);
        h.mix_i32(k.stock.food);
        h.mix_i32(k.population);
        h.mix_i32(k.military);
        h.mix_i32(k.territory);
        h.mix_u8(k.alive ? 1 : 0);
    }
    for (int a = 0; a < stances_.size(); ++a) {
        for (int b = 0; b < stances_.size(); ++b) {
            h.mix_u8(static_cast<std::uint8_t>(
                stances_.get(static_cast<KingdomId>(a), static_cast<KingdomId>(b))));
        }
    }
    return h.value();
}

bool Simulation::invariants_hold() const {
    if (!world_.valid()) {
        return false;
    }
    int alive_tiles = 0;
    for (const Kingdom& k : kingdoms_) {
        const int owned = world_.count_owned(k.id);
        if (owned != k.territory) {
            return false;
        }
        if (k.stock.gold < 0 || k.stock.food < 0 || k.population < 0 || k.military < 0) {
            return false;
        }
        alive_tiles += owned;
        if (k.alive && owned == 0) {
            return false;
        }
    }
    int owned_total = 0;
    for (int i = 0; i < world_.tile_count(); ++i) {
        const Tile& t = world_.at_index(i);
        if (t.owner != kUnowned) {
            ++owned_total;
            if (t.owner < 0 || t.owner >= static_cast<KingdomId>(kingdoms_.size())) {
                return false;
            }
            if (!is_land(t.terrain)) {
                return false;
            }
        }
    }
    return owned_total == alive_tiles;
}

SimResult Simulation::snapshot() const {
    SimResult r;
    r.config = cfg_;
    r.state_hash = state_hash();
    r.turns_run = turn_;
    r.last_decisions = last_decisions_;
    r.events = events_;
    for (const Kingdom& k : kingdoms_) {
        KingdomSnapshot s;
        s.id = k.id;
        s.name = k.name;
        s.strategy = k.strategy;
        s.gold = k.stock.gold;
        s.intelligence = k.stock.intelligence;
        s.control = k.stock.control;
        s.food = k.stock.food;
        s.population = k.population;
        s.military = k.military;
        s.territory = k.territory;
        s.alive = k.alive;
        r.kingdoms.push_back(std::move(s));
    }
    return r;
}

std::string render_map(const World& world) {
    std::ostringstream os;
    os << "Hex map (axial q across, r down). Glyphs: . plains  : farm  F forest  h hills  M mtn  ~ water\n";
    os << "Letters overlay owner id 0-9 when settled.\n";
    for (int r = 0; r < world.height(); ++r) {
        os << std::string(static_cast<std::size_t>(r % 2), ' ');
        for (int q = 0; q < world.width(); ++q) {
            const Hex h{static_cast<std::int16_t>(q), static_cast<std::int16_t>(r)};
            const Tile& t = world.at(h);
            char g = terrain_glyph(t.terrain);
            if (t.owner >= 0 && t.owner <= 9) {
                g = static_cast<char>('0' + t.owner);
            }
            os << g << ' ';
        }
        os << '\n';
    }
    return os.str();
}

std::string render_report(const SimResult& result) {
    std::vector<KingdomSnapshot> ranked = result.kingdoms;
    std::sort(ranked.begin(), ranked.end(), [](const KingdomSnapshot& a, const KingdomSnapshot& b) {
        const int as = a.territory * 10 + a.population + a.gold;
        const int bs = b.territory * 10 + b.population + b.gold;
        if (as != bs) {
            return as > bs;
        }
        return a.id < b.id;
    });

    std::ostringstream os;
    os << "XTGame report  seed=" << result.config.seed << "  turns=" << result.turns_run
       << "  map=" << result.config.width << "x" << result.config.height
       << "  hash=0x" << std::hex << result.state_hash << std::dec << "\n";
    os << std::left << std::setw(14) << "Kingdom" << std::setw(14) << "Strategy" << std::setw(6) << "Pop"
       << std::setw(6) << "Tiles" << std::setw(7) << "Gold" << std::setw(7) << "Food" << std::setw(6) << "I"
       << std::setw(6) << "C" << std::setw(6) << "Mil" << "Alive\n";
    for (const KingdomSnapshot& k : ranked) {
        os << std::left << std::setw(14) << k.name << std::setw(14) << strategy_name(k.strategy)
           << std::setw(6) << k.population << std::setw(6) << k.territory << std::setw(7) << k.gold
           << std::setw(7) << k.food << std::setw(6) << k.intelligence << std::setw(6) << k.control
           << std::setw(6) << k.military << (k.alive ? "yes" : "no") << "\n";
    }
    return os.str();
}

}  // namespace xtgame
