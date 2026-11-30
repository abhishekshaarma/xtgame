#include "xtgame/economy.hpp"

namespace xtgame {

Yield terrain_yield(Terrain t) {
    switch (t) {
    case Terrain::Plains: return {4, 2, 0};
    case Terrain::Farmland: return {8, 1, 0};
    case Terrain::Forest: return {2, 2, 2};
    case Terrain::Hills: return {1, 4, 1};
    case Terrain::Mountains: return {0, 6, 2};
    case Terrain::Water: return {0, 0, 0};
    }
    return {};
}

Yield tile_yield(const Tile& tile) {
    Yield y = terrain_yield(tile.terrain);
    const int mul = 100 + 25 * static_cast<int>(tile.development);
    y.food = y.food * mul / 100;
    y.gold = y.gold * mul / 100;
    y.intelligence = y.intelligence * mul / 100;
    if (tile.control >= 60) {
        y.gold += 1;
    }
    return y;
}

std::int32_t food_upkeep(std::int32_t population) {
    if (population <= 0) {
        return 0;
    }
    return (population + 9) / 10;
}

std::int32_t army_gold_upkeep(std::int32_t military) {
    if (military <= 0) {
        return 0;
    }
    return (military + 4) / 5;
}

std::int32_t population_capacity(int territory) {
    if (territory <= 0) {
        return 0;
    }
    return territory * 80;
}

EconomyTick apply_economy(Kingdom& k, const World& world) {
    EconomyTick tick;
    if (!k.alive) {
        return tick;
    }

    for (int i = 0; i < world.tile_count(); ++i) {
        const Tile& t = world.at_index(i);
        if (t.owner != k.id) {
            continue;
        }
        const Yield y = tile_yield(t);
        tick.food_produced += y.food;
        tick.gold_produced += y.gold;
        tick.intel_produced += y.intelligence;
    }

    tick.food_eaten = food_upkeep(k.population);
    tick.gold_upkeep = army_gold_upkeep(k.military);

    k.stock.food += tick.food_produced;
    k.stock.gold += tick.gold_produced;
    k.stock.intelligence += tick.intel_produced;

    k.stock.food -= tick.food_eaten;
    k.stock.gold -= tick.gold_upkeep;

    if (k.stock.gold < 0) {
        const std::int32_t debt = -k.stock.gold;
        k.stock.gold = 0;
        k.military -= (debt + 1) / 2;
        if (k.military < 0) {
            k.military = 0;
        }
    }

    const std::int32_t cap = population_capacity(k.territory);
    if (k.stock.food < 0) {
        tick.famine = true;
        const std::int32_t deficit = -k.stock.food;
        k.stock.food = 0;
        tick.pop_delta = -deficit * 3;
        k.stock.control -= 4;
        if (k.stock.control < 0) {
            k.stock.control = 0;
        }
    } else if (k.stock.food > 0 && k.population < cap) {
        tick.pop_delta = k.stock.food / 3;
        if (tick.pop_delta > 12) {
            tick.pop_delta = 12;
        }
        k.stock.food -= tick.pop_delta;
        k.stock.control += 1;
        if (k.stock.control > 100) {
            k.stock.control = 100;
        }
    }

    k.population += tick.pop_delta;
    if (k.population < 0) {
        k.population = 0;
    }
    if (k.population > cap) {
        k.population = cap;
    }
    if (k.population == 0 || k.territory == 0) {
        k.alive = false;
        k.military = 0;
    }
    return tick;
}

}  // namespace xtgame
