#pragma once

#include "xtgame/types.hpp"
#include "xtgame/world.hpp"
#include "xtgame/kingdom.hpp"

namespace xtgame {

struct Yield {
    std::int32_t food = 0;
    std::int32_t gold = 0;
    std::int32_t intelligence = 0;
};

Yield terrain_yield(Terrain t);
Yield tile_yield(const Tile& tile);

std::int32_t food_upkeep(std::int32_t population);
std::int32_t army_gold_upkeep(std::int32_t military);
std::int32_t population_capacity(int territory);

struct EconomyTick {
    std::int32_t food_produced = 0;
    std::int32_t gold_produced = 0;
    std::int32_t intel_produced = 0;
    std::int32_t food_eaten = 0;
    std::int32_t gold_upkeep = 0;
    std::int32_t pop_delta = 0;
    bool famine = false;
};

EconomyTick apply_economy(Kingdom& k, const World& world);

// Centralized costs so AI, validation, and tests share one source of truth.
inline constexpr std::int32_t kExpandGoldCost = 12;
inline constexpr std::int32_t kDevelopGoldCost = 18;
inline constexpr std::int32_t kRaiseArmyGoldCost = 10;
inline constexpr std::int32_t kRaiseArmyGain = 6;
inline constexpr std::int32_t kIntelGoldCost = 8;
inline constexpr std::int32_t kIntelGain = 5;
inline constexpr std::int32_t kFortifyGoldCost = 10;

}  // namespace xtgame
