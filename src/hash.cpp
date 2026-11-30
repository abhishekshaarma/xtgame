#include "xtgame/hash.hpp"

#include <cstring>

namespace xtgame {

void StateHash::mix_u8(std::uint8_t v) {
    h_ ^= v;
    h_ *= kPrime;
}

void StateHash::mix_u16(std::uint16_t v) {
    mix_u8(static_cast<std::uint8_t>(v));
    mix_u8(static_cast<std::uint8_t>(v >> 8));
}

void StateHash::mix_u32(std::uint32_t v) {
    mix_u16(static_cast<std::uint16_t>(v));
    mix_u16(static_cast<std::uint16_t>(v >> 16));
}

void StateHash::mix_u64(std::uint64_t v) {
    mix_u32(static_cast<std::uint32_t>(v));
    mix_u32(static_cast<std::uint32_t>(v >> 32));
}

void StateHash::mix_i32(std::int32_t v) {
    mix_u32(static_cast<std::uint32_t>(v));
}

void StateHash::mix_i16(std::int16_t v) {
    mix_u16(static_cast<std::uint16_t>(v));
}

void StateHash::mix_bytes(const void* data, std::size_t n) {
    const auto* p = static_cast<const std::uint8_t*>(data);
    for (std::size_t i = 0; i < n; ++i) {
        mix_u8(p[i]);
    }
}

void StateHash::mix_string(std::string_view s) {
    mix_u64(s.size());
    mix_bytes(s.data(), s.size());
}

}  // namespace xtgame
