#pragma once

#include <cstdint>
#include <string_view>

namespace xtgame {

using KingdomId = std::int16_t;
using Turn = std::int32_t;

inline constexpr KingdomId kUnowned = -1;
inline constexpr std::uint8_t kMaxDevelopment = 3;
inline constexpr int kMaxKingdoms = 16;

enum class Terrain : std::uint8_t {
    Plains,
    Farmland,
    Forest,
    Hills,
    Mountains,
    Water
};

enum class Strategy : std::uint8_t {
    Expansionist,
    Economic,
    Defensive,
    Aggressive,
    Balanced
};

enum class Stance : std::uint8_t {
    Peace,
    War,
    Alliance
};

enum class ActionType : std::uint8_t {
    Expand,
    Develop,
    RaiseArmy,
    HarvestIntel,
    Fortify,
    DeclareWar,
    OfferPeace
};

enum class EventKind : std::uint8_t {
    Expand,
    ExpandFail,
    Develop,
    RaiseArmy,
    HarvestIntel,
    Fortify,
    WarDeclared,
    PeaceMade,
    Battle,
    Conquest,
    InvalidAction,
    Famine,
    Growth
};

inline std::string_view terrain_name(Terrain t) {
    switch (t) {
    case Terrain::Plains: return "plains";
    case Terrain::Farmland: return "farmland";
    case Terrain::Forest: return "forest";
    case Terrain::Hills: return "hills";
    case Terrain::Mountains: return "mountains";
    case Terrain::Water: return "water";
    }
    return "unknown";
}

inline char terrain_glyph(Terrain t) {
    switch (t) {
    case Terrain::Plains: return '.';
    case Terrain::Farmland: return ':';
    case Terrain::Forest: return 'F';
    case Terrain::Hills: return 'h';
    case Terrain::Mountains: return 'M';
    case Terrain::Water: return '~';
    }
    return '?';
}

inline std::string_view strategy_name(Strategy s) {
    switch (s) {
    case Strategy::Expansionist: return "expansionist";
    case Strategy::Economic: return "economic";
    case Strategy::Defensive: return "defensive";
    case Strategy::Aggressive: return "aggressive";
    case Strategy::Balanced: return "balanced";
    }
    return "unknown";
}

inline std::string_view action_name(ActionType t) {
    switch (t) {
    case ActionType::Expand: return "expand";
    case ActionType::Develop: return "develop";
    case ActionType::RaiseArmy: return "raise_army";
    case ActionType::HarvestIntel: return "harvest_intel";
    case ActionType::Fortify: return "fortify";
    case ActionType::DeclareWar: return "declare_war";
    case ActionType::OfferPeace: return "offer_peace";
    }
    return "unknown";
}

inline bool is_land(Terrain t) { return t != Terrain::Water; }

}  // namespace xtgame
