#pragma once

#include <array>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <ostream>

namespace xtgame {

// Axial hex coordinates (pointy-top). Cube z is implicit: z = -q - r.
struct Hex {
    std::int16_t q = 0;
    std::int16_t r = 0;

    constexpr Hex() = default;
    constexpr Hex(std::int16_t q_, std::int16_t r_) : q(q_), r(r_) {}

    constexpr Hex operator+(Hex o) const {
        return Hex(static_cast<std::int16_t>(q + o.q), static_cast<std::int16_t>(r + o.r));
    }
    constexpr Hex operator-(Hex o) const {
        return Hex(static_cast<std::int16_t>(q - o.q), static_cast<std::int16_t>(r - o.r));
    }
    constexpr Hex operator-() const {
        return Hex(static_cast<std::int16_t>(-q), static_cast<std::int16_t>(-r));
    }
    constexpr bool operator==(Hex o) const { return q == o.q && r == o.r; }
    constexpr bool operator!=(Hex o) const { return !(*this == o); }
    constexpr bool operator<(Hex o) const { return q < o.q || (q == o.q && r < o.r); }
};

inline constexpr std::array<Hex, 6> kHexDirections{{
    Hex{1, 0},
    Hex{1, -1},
    Hex{0, -1},
    Hex{-1, 0},
    Hex{-1, 1},
    Hex{0, 1},
}};

constexpr int hex_distance(Hex a, Hex b) {
    const int dq = static_cast<int>(a.q) - static_cast<int>(b.q);
    const int dr = static_cast<int>(a.r) - static_cast<int>(b.r);
    return (std::abs(dq) + std::abs(dq + dr) + std::abs(dr)) / 2;
}

constexpr Hex hex_neighbor(Hex h, int dir) {
    return h + kHexDirections[static_cast<std::size_t>(dir) % 6];
}

inline std::array<Hex, 6> hex_neighbors(Hex h) {
    std::array<Hex, 6> out{};
    for (int i = 0; i < 6; ++i) {
        out[static_cast<std::size_t>(i)] = hex_neighbor(h, i);
    }
    return out;
}

constexpr int hex_length(Hex h) { return hex_distance(h, Hex{}); }

inline std::ostream& operator<<(std::ostream& os, Hex h) {
    return os << '(' << h.q << ',' << h.r << ')';
}

}  // namespace xtgame

template <>
struct std::hash<xtgame::Hex> {
    std::size_t operator()(xtgame::Hex h) const noexcept {
        const auto q = static_cast<std::uint32_t>(static_cast<std::int32_t>(h.q));
        const auto r = static_cast<std::uint32_t>(static_cast<std::int32_t>(h.r));
        return (static_cast<std::size_t>(q) << 16) ^ static_cast<std::size_t>(r);
    }
};
