#pragma once

#include "xtgame/types.hpp"

#include <vector>

namespace xtgame {

class StanceMatrix {
public:
    StanceMatrix() = default;
    explicit StanceMatrix(int n);

    int size() const { return n_; }
    Stance get(KingdomId a, KingdomId b) const;
    void set(KingdomId a, KingdomId b, Stance s);
    bool at_war(KingdomId a, KingdomId b) const;
    bool allied(KingdomId a, KingdomId b) const;

private:
    int n_ = 0;
    std::vector<Stance> data_;
    int index(KingdomId a, KingdomId b) const;
};

}  // namespace xtgame
