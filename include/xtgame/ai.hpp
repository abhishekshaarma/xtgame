#pragma once

#include "xtgame/action.hpp"
#include "xtgame/diplomacy.hpp"
#include "xtgame/kingdom.hpp"
#include "xtgame/world.hpp"

#include <vector>

namespace xtgame {

struct SimView {
    const World* world = nullptr;
    const std::vector<Kingdom>* kingdoms = nullptr;
    const StanceMatrix* stances = nullptr;
    Turn turn = 0;
};

std::vector<Decision> propose_actions(const SimView& view, KingdomId id);

}  // namespace xtgame
