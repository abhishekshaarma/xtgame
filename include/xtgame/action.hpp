#pragma once

#include "xtgame/diplomacy.hpp"
#include "xtgame/hex.hpp"
#include "xtgame/kingdom.hpp"
#include "xtgame/types.hpp"
#include "xtgame/world.hpp"

#include <cstdint>
#include <vector>

namespace xtgame {

struct Action {
    ActionType type = ActionType::Expand;
    KingdomId actor = kUnowned;
    Hex target{};
    KingdomId other = kUnowned;
    std::int32_t magnitude = 0;
};

inline bool operator<(const Action& a, const Action& b) {
    if (a.type != b.type) {
        return static_cast<int>(a.type) < static_cast<int>(b.type);
    }
    if (a.actor != b.actor) {
        return a.actor < b.actor;
    }
    if (a.target != b.target) {
        return a.target < b.target;
    }
    if (a.other != b.other) {
        return a.other < b.other;
    }
    return a.magnitude < b.magnitude;
}

struct Event {
    Turn turn = 0;
    EventKind kind = EventKind::InvalidAction;
    KingdomId actor = kUnowned;
    KingdomId other = kUnowned;
    Hex hex{};
    std::int32_t value = 0;
};

struct Decision {
    Action action;
    int score = 0;
    const char* reason = "";
};

enum class ActionStatus : std::uint8_t { Ok, Rejected };

ActionStatus validate_action(const Action& a, const World& world,
                             const std::vector<Kingdom>& kingdoms,
                             const StanceMatrix& stances);

}  // namespace xtgame
