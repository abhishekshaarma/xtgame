#include "xtgame/action.hpp"
#include "xtgame/economy.hpp"

namespace xtgame {
namespace {

const Kingdom* find_kingdom(const std::vector<Kingdom>& ks, KingdomId id) {
    for (const Kingdom& k : ks) {
        if (k.id == id) {
            return &k;
        }
    }
    return nullptr;
}

bool adjacent_owned(const World& world, Hex h, KingdomId id) {
    for (Hex n : world.neighbors_in_bounds(h)) {
        if (world.at(n).owner == id) {
            return true;
        }
    }
    return false;
}

}  // namespace

ActionStatus validate_action(const Action& a, const World& world,
                             const std::vector<Kingdom>& kingdoms,
                             const StanceMatrix& stances) {
    const Kingdom* k = find_kingdom(kingdoms, a.actor);
    if (!k || !k->alive) {
        return ActionStatus::Rejected;
    }

    switch (a.type) {
    case ActionType::Expand: {
        if (!world.can_settle(a.target) || !adjacent_owned(world, a.target, a.actor)) {
            return ActionStatus::Rejected;
        }
        const Tile& t = world.at(a.target);
        if (t.owner == a.actor) {
            return ActionStatus::Rejected;
        }
        if (t.owner != kUnowned && !stances.at_war(a.actor, t.owner)) {
            return ActionStatus::Rejected;
        }
        if (k->stock.gold < kExpandGoldCost) {
            return ActionStatus::Rejected;
        }
        return ActionStatus::Ok;
    }
    case ActionType::Develop: {
        if (!world.in_bounds(a.target)) {
            return ActionStatus::Rejected;
        }
        const Tile& t = world.at(a.target);
        if (t.owner != a.actor || t.development >= kMaxDevelopment) {
            return ActionStatus::Rejected;
        }
        if (k->stock.gold < kDevelopGoldCost) {
            return ActionStatus::Rejected;
        }
        return ActionStatus::Ok;
    }
    case ActionType::RaiseArmy:
        return k->stock.gold >= kRaiseArmyGoldCost ? ActionStatus::Ok : ActionStatus::Rejected;
    case ActionType::HarvestIntel:
        return k->stock.gold >= kIntelGoldCost ? ActionStatus::Ok : ActionStatus::Rejected;
    case ActionType::Fortify: {
        if (!world.in_bounds(a.target) || world.at(a.target).owner != a.actor) {
            return ActionStatus::Rejected;
        }
        return k->stock.gold >= kFortifyGoldCost ? ActionStatus::Ok : ActionStatus::Rejected;
    }
    case ActionType::DeclareWar: {
        const Kingdom* o = find_kingdom(kingdoms, a.other);
        if (!o || !o->alive || a.other == a.actor) {
            return ActionStatus::Rejected;
        }
        if (stances.at_war(a.actor, a.other)) {
            return ActionStatus::Rejected;
        }
        return ActionStatus::Ok;
    }
    case ActionType::OfferPeace: {
        const Kingdom* o = find_kingdom(kingdoms, a.other);
        if (!o || a.other == a.actor) {
            return ActionStatus::Rejected;
        }
        return stances.at_war(a.actor, a.other) ? ActionStatus::Ok : ActionStatus::Rejected;
    }
    }
    return ActionStatus::Rejected;
}

}  // namespace xtgame
