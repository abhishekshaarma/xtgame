#pragma once

#include <cstdint>

namespace xtgame {

// PCG32 (permuted congruential generator). Sequence is fully determined by the
// 64-bit seed. Bounded integers use Lemire's method so results do not depend
// on libstdc++/libc++ distribution implementations.
class Rng {
public:
    Rng() : Rng(0x853c49e6748fea9bULL) {}
    explicit Rng(std::uint64_t seed);

    std::uint32_t next_u32();
    std::uint64_t next_u64();

    // Uniform in [0, n). Returns 0 if n == 0.
    std::uint32_t next_bounded(std::uint32_t n);

    int next_int(int lo_inclusive, int hi_inclusive);

    std::uint64_t state() const { return state_; }

private:
    std::uint64_t state_ = 0;
    std::uint64_t inc_ = 0;
};

std::uint64_t splitmix64(std::uint64_t& state);

}  // namespace xtgame
