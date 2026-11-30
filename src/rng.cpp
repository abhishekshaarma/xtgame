#include "xtgame/rng.hpp"

namespace xtgame {

std::uint64_t splitmix64(std::uint64_t& state) {
    state += 0x9e3779b97f4a7c15ULL;
    std::uint64_t z = state;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

Rng::Rng(std::uint64_t seed) {
    std::uint64_t sm = seed;
    const std::uint64_t init_state = splitmix64(sm);
    const std::uint64_t init_seq = splitmix64(sm) | 1ULL;
    state_ = 0;
    inc_ = (init_seq << 1U) | 1ULL;
    next_u32();
    state_ += init_state;
    next_u32();
}

std::uint32_t Rng::next_u32() {
    const std::uint64_t old = state_;
    state_ = old * 6364136223846793005ULL + inc_;
    const std::uint32_t xorshifted =
        static_cast<std::uint32_t>(((old >> 18U) ^ old) >> 27U);
    const std::uint32_t rot = static_cast<std::uint32_t>(old >> 59U);
    return (xorshifted >> rot) | (xorshifted << ((static_cast<std::uint32_t>(-static_cast<std::int32_t>(rot))) & 31U));
}

std::uint64_t Rng::next_u64() {
    const std::uint64_t hi = next_u32();
    const std::uint64_t lo = next_u32();
    return (hi << 32U) | lo;
}

std::uint32_t Rng::next_bounded(std::uint32_t n) {
    if (n <= 1U) {
        return 0;
    }
    std::uint32_t x = next_u32();
    std::uint64_t m = static_cast<std::uint64_t>(x) * static_cast<std::uint64_t>(n);
    auto l = static_cast<std::uint32_t>(m);
    if (l < n) {
        const std::uint32_t t = static_cast<std::uint32_t>(-static_cast<std::int32_t>(n)) % n;
        while (l < t) {
            x = next_u32();
            m = static_cast<std::uint64_t>(x) * static_cast<std::uint64_t>(n);
            l = static_cast<std::uint32_t>(m);
        }
    }
    return static_cast<std::uint32_t>(m >> 32U);
}

int Rng::next_int(int lo_inclusive, int hi_inclusive) {
    if (hi_inclusive <= lo_inclusive) {
        return lo_inclusive;
    }
    const auto span = static_cast<std::uint32_t>(hi_inclusive - lo_inclusive + 1);
    return lo_inclusive + static_cast<int>(next_bounded(span));
}

}  // namespace xtgame
