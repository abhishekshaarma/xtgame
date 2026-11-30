#include "xtgame/world.hpp"

namespace xtgame {

World::World(int width, int height)
    : width_(width), height_(height), tiles_(static_cast<std::size_t>(width * height)) {}

bool World::in_bounds(Hex h) const {
    return h.q >= 0 && h.r >= 0 && static_cast<int>(h.q) < width_ && static_cast<int>(h.r) < height_;
}

int World::index_of(Hex h) const {
    return static_cast<int>(h.r) * width_ + static_cast<int>(h.q);
}

Hex World::hex_at(int index) const {
    return Hex{static_cast<std::int16_t>(index % width_),
               static_cast<std::int16_t>(index / width_)};
}

Tile& World::at(Hex h) { return tiles_[static_cast<std::size_t>(index_of(h))]; }
const Tile& World::at(Hex h) const { return tiles_[static_cast<std::size_t>(index_of(h))]; }
Tile& World::at_index(int i) { return tiles_[static_cast<std::size_t>(i)]; }
const Tile& World::at_index(int i) const { return tiles_[static_cast<std::size_t>(i)]; }

std::vector<Hex> World::neighbors_in_bounds(Hex h) const {
    std::vector<Hex> out;
    out.reserve(6);
    for (Hex n : hex_neighbors(h)) {
        if (in_bounds(n)) {
            out.push_back(n);
        }
    }
    return out;
}

std::vector<Hex> World::owned_tiles(KingdomId id) const {
    std::vector<Hex> out;
    for (int i = 0; i < tile_count(); ++i) {
        if (tiles_[static_cast<std::size_t>(i)].owner == id) {
            out.push_back(hex_at(i));
        }
    }
    return out;
}

std::vector<Hex> World::expansion_targets(KingdomId id) const {
    std::vector<char> seen(static_cast<std::size_t>(tile_count()), 0);
    std::vector<Hex> out;
    for (Hex owned : owned_tiles(id)) {
        for (Hex n : neighbors_in_bounds(owned)) {
            if (!can_settle(n)) {
                continue;
            }
            const Tile& t = at(n);
            if (t.owner == id) {
                continue;
            }
            const int idx = index_of(n);
            if (seen[static_cast<std::size_t>(idx)]) {
                continue;
            }
            seen[static_cast<std::size_t>(idx)] = 1;
            out.push_back(n);
        }
    }
    return out;
}

int World::count_owned(KingdomId id) const {
    int n = 0;
    for (const Tile& t : tiles_) {
        if (t.owner == id) {
            ++n;
        }
    }
    return n;
}

bool World::can_settle(Hex h) const {
    return in_bounds(h) && is_land(at(h).terrain);
}

void World::generate(Rng& rng) {
    tiles_.assign(static_cast<std::size_t>(width_ * height_), Tile{});
    for (int i = 0; i < tile_count(); ++i) {
        const int roll = static_cast<int>(rng.next_bounded(100));
        Terrain t = Terrain::Plains;
        if (roll < 14) {
            t = Terrain::Water;
        } else if (roll < 22) {
            t = Terrain::Mountains;
        } else if (roll < 36) {
            t = Terrain::Hills;
        } else if (roll < 50) {
            t = Terrain::Forest;
        } else if (roll < 62) {
            t = Terrain::Farmland;
        } else {
            t = Terrain::Plains;
        }
        tiles_[static_cast<std::size_t>(i)].terrain = t;
        tiles_[static_cast<std::size_t>(i)].control = 0;
    }

    // Two smoothing passes keep coasts clustered without extra allocations of maps.
    std::vector<Terrain> next(tiles_.size());
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < tile_count(); ++i) {
            const Hex h = hex_at(i);
            int water = 0;
            int land = 0;
            for (Hex n : neighbors_in_bounds(h)) {
                if (at(n).terrain == Terrain::Water) {
                    ++water;
                } else {
                    ++land;
                }
            }
            Terrain t = at_index(i).terrain;
            if (water >= 4) {
                t = Terrain::Water;
            } else if (t == Terrain::Water && land >= 5) {
                t = Terrain::Plains;
            }
            next[static_cast<std::size_t>(i)] = t;
        }
        for (int i = 0; i < tile_count(); ++i) {
            tiles_[static_cast<std::size_t>(i)].terrain = next[static_cast<std::size_t>(i)];
        }
    }
}

bool World::valid() const {
    if (width_ <= 0 || height_ <= 0) {
        return false;
    }
    if (static_cast<int>(tiles_.size()) != tile_count()) {
        return false;
    }
    int land = 0;
    for (const Tile& t : tiles_) {
        if (is_land(t.terrain)) {
            ++land;
        }
        if (t.development > kMaxDevelopment) {
            return false;
        }
        if (t.control > 100) {
            return false;
        }
    }
    return land * 5 >= tile_count() * 2;  // at least 40% land
}

}  // namespace xtgame
