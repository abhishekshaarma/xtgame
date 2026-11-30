#pragma once

#include "xtgame/hex.hpp"
#include "xtgame/types.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace xtgame {

struct Resources {
    std::int32_t gold = 0;          // G
    std::int32_t intelligence = 0;  // I
    std::int32_t control = 0;       // C (kingdom-wide stability)
    std::int32_t food = 0;
};

struct Kingdom {
    KingdomId id = kUnowned;
    std::string name;
    Strategy strategy = Strategy::Balanced;
    Hex capital{};
    Resources stock;
    std::int32_t population = 0;
    std::int32_t military = 0;
    std::int32_t territory = 0;
    bool alive = true;

    std::int32_t power() const {
        return military * 2 + stock.intelligence + stock.control / 4 + territory;
    }
};

std::string_view kingdom_name_at(int index);
Strategy strategy_for_index(int index);

}  // namespace xtgame
