#pragma once

#include "xtgame/hex.hpp"
#include "xtgame/rng.hpp"
#include "xtgame/types.hpp"

#include <optional>
#include <vector>

namespace xtgame {

struct Tile {
    Terrain terrain = Terrain::Plains;
    KingdomId owner = kUnowned;
    std::uint8_t development = 0;
    std::uint8_t control = 0;  // 0-100 local control (original "C" resource)
};

class World {
public:
    World() = default;
    World(int width, int height);

    int width() const { return width_; }
    int height() const { return height_; }
    int tile_count() const { return width_ * height_; }

    bool in_bounds(Hex h) const;
    int index_of(Hex h) const;
    Hex hex_at(int index) const;

    Tile& at(Hex h);
    const Tile& at(Hex h) const;
    Tile& at_index(int i);
    const Tile& at_index(int i) const;

    std::vector<Hex> neighbors_in_bounds(Hex h) const;
    std::vector<Hex> owned_tiles(KingdomId id) const;
    std::vector<Hex> expansion_targets(KingdomId id) const;

    int count_owned(KingdomId id) const;
    bool can_settle(Hex h) const;

    void generate(Rng& rng);
    bool valid() const;

    const std::vector<Tile>& tiles() const { return tiles_; }

private:
    int width_ = 0;
    int height_ = 0;
    std::vector<Tile> tiles_;
};

}  // namespace xtgame
