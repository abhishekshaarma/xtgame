#pragma once

#include <cstdint>
#include <string_view>

namespace xtgame {

// FNV-1a 64-bit. Used as a simulation fingerprint, not a cryptographic hash.
class StateHash {
public:
    void mix_u8(std::uint8_t v);
    void mix_u16(std::uint16_t v);
    void mix_u32(std::uint32_t v);
    void mix_u64(std::uint64_t v);
    void mix_i32(std::int32_t v);
    void mix_i16(std::int16_t v);
    void mix_bytes(const void* data, std::size_t n);
    void mix_string(std::string_view s);

    std::uint64_t value() const { return h_; }

private:
    std::uint64_t h_ = 14695981039346656037ULL;
    static constexpr std::uint64_t kPrime = 1099511628211ULL;
};

}  // namespace xtgame
