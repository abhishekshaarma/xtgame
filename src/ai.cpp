#include "xtgame/ai.hpp"
#include "xtgame/economy.hpp"

#include <algorithm>
#include <array>

namespace xtgame {
namespace {

struct Weights {
    int expand_empty = 40;
    int expand_enemy = 10;
    int develop = 30;
    int army = 20;
    int intel = 15;
    int fortify = 15;
    int war = 5;
    int peace = 5;
};

Weights weights_for(Strategy s) {
    switch (s) {
    case Strategy::Expansionist:
        return {70, 25, 15, 20, 8, 8, 12, 2};
    case Strategy::Economic:
        return {25, 5, 70, 10, 20, 15, 2, 10};
    case Strategy::Defensive:
        return {15, 8, 25, 35, 12, 70, 2, 25};
    case Strategy::Aggressive:
        return {35, 70, 10, 55, 25, 15, 60, 0};
    case Strategy::Balanced:
        return {40, 20, 35, 25, 18, 20, 12, 12};
    }
    return {};
}

const Kingdom* kingdom(const std::vector<Kingdom>& ks, KingdomId id) {
    for (const Kingdom& k : ks) {
        if (k.id == id) {
            return &k;
        }
    }
    return nullptr;
}

int food_pressure(const Kingdom& k) {
    const std::int32_t need = food_upkeep(k.population);
    if (k.stock.food >= need * 3) {
        return 0;
    }
    if (k.stock.food >= need) {
        return 10;
    }
    return 40;
}

}  // namespace

std::vector<Decision> propose_actions(const SimView& view, KingdomId id) {
    const Kingdom* self = kingdom(*view.kingdoms, id);
    if (!self || !self->alive || view.world == nullptr || view.stances == nullptr) {
        return {};
    }

    const Weights w = weights_for(self->strategy);
    const int hunger = food_pressure(*self);
    std::vector<Decision> scored;
    scored.reserve(24);

    const std::vector<Hex> targets = view.world->expansion_targets(id);
    for (Hex h : targets) {
        const Tile& t = view.world->at(h);
        Action a{ActionType::Expand, id, h, t.owner, 0};
        if (validate_action(a, *view.world, *view.kingdoms, *view.stances) != ActionStatus::Ok) {
            continue;
        }
        int score = (t.owner == kUnowned) ? w.expand_empty : w.expand_enemy;
        const Yield y = tile_yield(t);
        score += y.food * 3 + y.gold * 2 + y.intelligence;
        if (hunger > 0) {
            score += y.food * 4;
        }
        if (t.terrain == Terrain::Farmland) {
            score += 8;
        }
        if (t.terrain == Terrain::Mountains && self->strategy == Strategy::Economic) {
            score += 6;
        }
        const char* reason = t.owner == kUnowned ? "claim open land" : "conquer rival tile";
        scored.push_back(Decision{a, score, reason});
    }

    const std::vector<Hex> owned = view.world->owned_tiles(id);
    for (Hex h : owned) {
        Action dev{ActionType::Develop, id, h, kUnowned, 0};
        if (validate_action(dev, *view.world, *view.kingdoms, *view.stances) == ActionStatus::Ok) {
            const Yield y = tile_yield(view.world->at(h));
            int score = w.develop + y.gold + y.food;
            if (self->strategy == Strategy::Economic) {
                score += 10;
            }
            scored.push_back(Decision{dev, score, "raise tile yields"});
        }
        Action fort{ActionType::Fortify, id, h, kUnowned, 0};
        if (validate_action(fort, *view.world, *view.kingdoms, *view.stances) == ActionStatus::Ok) {
            int score = w.fortify;
            if (h == self->capital) {
                score += 20;
                scored.push_back(Decision{fort, score, "fortify capital"});
            } else if (view.world->at(h).control < 40) {
                score += 8;
                scored.push_back(Decision{fort, score, "raise local control"});
            }
        }
    }

    Action army{ActionType::RaiseArmy, id, self->capital, kUnowned, 0};
    if (validate_action(army, *view.world, *view.kingdoms, *view.stances) == ActionStatus::Ok) {
        int score = w.army;
        if (self->military < self->territory * 2) {
            score += 15;
        }
        scored.push_back(Decision{army, score, "recruit soldiers"});
    }

    Action intel{ActionType::HarvestIntel, id, self->capital, kUnowned, 0};
    if (validate_action(intel, *view.world, *view.kingdoms, *view.stances) == ActionStatus::Ok) {
        scored.push_back(Decision{intel, w.intel, "invest in intelligence"});
    }

    for (const Kingdom& other : *view.kingdoms) {
        if (!other.alive || other.id == id) {
            continue;
        }
        if (!view.stances->at_war(id, other.id)) {
            Action war{ActionType::DeclareWar, id, other.capital, other.id, 0};
            if (validate_action(war, *view.world, *view.kingdoms, *view.stances) == ActionStatus::Ok) {
                int score = w.war;
                if (self->power() > other.power() + 8) {
                    score += 20;
                } else {
                    score -= 15;
                }
                if (self->stock.gold < 20) {
                    score -= 20;
                }
                if (score > 10) {
                    scored.push_back(Decision{war, score, "favorable power ratio"});
                }
            }
        } else {
            Action peace{ActionType::OfferPeace, id, other.capital, other.id, 0};
            if (validate_action(peace, *view.world, *view.kingdoms, *view.stances) == ActionStatus::Ok) {
                int score = w.peace;
                if (self->power() + 10 < other.power()) {
                    score += 25;
                }
                if (hunger >= 40) {
                    score += 20;
                }
                scored.push_back(Decision{peace, score, "war is draining"});
            }
        }
    }

    std::sort(scored.begin(), scored.end(), [](const Decision& a, const Decision& b) {
        if (a.score != b.score) {
            return a.score > b.score;
        }
        return a.action < b.action;
    });

    std::vector<Decision> chosen;
    std::array<char, 8> used{};
    for (const Decision& d : scored) {
        const int ti = static_cast<int>(d.action.type);
        if (used[static_cast<std::size_t>(ti)]) {
            continue;
        }
        if (d.score <= 0) {
            continue;
        }
        used[static_cast<std::size_t>(ti)] = 1;
        chosen.push_back(d);
        if (chosen.size() >= 2) {
            break;
        }
    }
    return chosen;
}

}  // namespace xtgame
