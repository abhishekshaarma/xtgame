#include "xtgame/diplomacy.hpp"

namespace xtgame {

StanceMatrix::StanceMatrix(int n) : n_(n), data_(static_cast<std::size_t>(n * n), Stance::Peace) {
    for (int i = 0; i < n_; ++i) {
        data_[static_cast<std::size_t>(i * n_ + i)] = Stance::Alliance;
    }
}

int StanceMatrix::index(KingdomId a, KingdomId b) const {
    return static_cast<int>(a) * n_ + static_cast<int>(b);
}

Stance StanceMatrix::get(KingdomId a, KingdomId b) const {
    if (a < 0 || b < 0 || a >= n_ || b >= n_) {
        return Stance::Peace;
    }
    return data_[static_cast<std::size_t>(index(a, b))];
}

void StanceMatrix::set(KingdomId a, KingdomId b, Stance s) {
    if (a < 0 || b < 0 || a >= n_ || b >= n_ || a == b) {
        return;
    }
    data_[static_cast<std::size_t>(index(a, b))] = s;
    data_[static_cast<std::size_t>(index(b, a))] = s;
}

bool StanceMatrix::at_war(KingdomId a, KingdomId b) const {
    return get(a, b) == Stance::War;
}

bool StanceMatrix::allied(KingdomId a, KingdomId b) const {
    return get(a, b) == Stance::Alliance;
}

}  // namespace xtgame
