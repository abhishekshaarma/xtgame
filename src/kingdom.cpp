#include "xtgame/kingdom.hpp"

#include <array>

namespace xtgame {
namespace {

constexpr std::array<std::string_view, 16> kNames{{
    "Aurelia",
    "Blackwood",
    "Caldara",
    "Dunharrow",
    "Erelon",
    "Frostmark",
    "Gilded Vale",
    "Highmere",
    "Ironvale",
    "Jorvik",
    "Kestrel",
    "Lorien",
    "Marenth",
    "Northwatch",
    "Oathfen",
    "Ravenhold",
}};

}  // namespace

std::string_view kingdom_name_at(int index) {
    const int n = static_cast<int>(kNames.size());
    int i = index % n;
    if (i < 0) {
        i += n;
    }
    return kNames[static_cast<std::size_t>(i)];
}

Strategy strategy_for_index(int index) {
    return static_cast<Strategy>(static_cast<int>(index % 5 + 5) % 5);
}

}  // namespace xtgame
