#include "xtgame/analytics.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace xtgame {

namespace {

int score_of(const KingdomSnapshot& k) {
    return k.territory * 10 + k.population + k.gold;
}

KingdomId winner_id(const SimResult& r) {
    KingdomId best = kUnowned;
    int best_s = -1;
    for (const KingdomSnapshot& k : r.kingdoms) {
        const int s = score_of(k);
        if (s > best_s || (s == best_s && k.id < best)) {
            best_s = s;
            best = k.id;
        }
    }
    return best;
}

}  // namespace

AggregateReport aggregate(const std::vector<SimResult>& results) {
    AggregateReport out;
    out.runs = static_cast<int>(results.size());
    out.results = results;
    out.by_strategy.assign(5, StrategyStats{});
    for (int i = 0; i < 5; ++i) {
        out.by_strategy[static_cast<std::size_t>(i)].strategy = static_cast<Strategy>(i);
    }

    for (const SimResult& r : results) {
        const KingdomId win = winner_id(r);
        for (const KingdomSnapshot& k : r.kingdoms) {
            StrategyStats& st = out.by_strategy[static_cast<std::size_t>(k.strategy)];
            st.samples += 1;
            st.mean_territory += k.territory;
            st.mean_population += k.population;
            st.mean_gold += k.gold;
            if (k.id == win) {
                st.wins += 1;
            }
        }
    }
    for (StrategyStats& st : out.by_strategy) {
        if (st.samples > 0) {
            st.mean_territory /= st.samples;
            st.mean_population /= st.samples;
            st.mean_gold /= st.samples;
        }
    }
    return out;
}

std::string render_aggregate(const AggregateReport& report) {
    std::ostringstream os;
    os << "Aggregated " << report.runs << " simulation(s)\n";
    os << std::left << std::setw(14) << "Strategy" << std::setw(8) << "n"
       << std::setw(10) << "Wins" << std::setw(12) << "AvgTiles" << std::setw(12) << "AvgPop"
       << "AvgGold\n";
    for (const StrategyStats& st : report.by_strategy) {
        if (st.samples == 0) {
            continue;
        }
        os << std::left << std::setw(14) << strategy_name(st.strategy) << std::setw(8) << st.samples
           << std::setw(10) << st.wins << std::setw(12) << std::fixed << std::setprecision(1)
           << st.mean_territory << std::setw(12) << st.mean_population << st.mean_gold << "\n";
    }
    return os.str();
}

std::string render_csv(const std::vector<SimResult>& results) {
    std::ostringstream os;
    os << "seed,turns,hash,kingdom_id,name,strategy,population,territory,gold,food,intelligence,control,military,alive\n";
    for (const SimResult& r : results) {
        for (const KingdomSnapshot& k : r.kingdoms) {
            os << r.config.seed << ',' << r.turns_run << ",0x" << std::hex << r.state_hash << std::dec << ','
               << k.id << ',' << k.name << ',' << strategy_name(k.strategy) << ',' << k.population << ','
               << k.territory << ',' << k.gold << ',' << k.food << ',' << k.intelligence << ',' << k.control
               << ',' << k.military << ',' << (k.alive ? 1 : 0) << "\n";
        }
    }
    return os.str();
}

std::string render_decisions(const std::vector<Decision>& decisions, const std::vector<Kingdom>& kingdoms) {
    std::ostringstream os;
    os << "AI decisions\n";
    for (const Decision& d : decisions) {
        std::string name = "?";
        for (const Kingdom& k : kingdoms) {
            if (k.id == d.action.actor) {
                name = k.name;
                break;
            }
        }
        os << "  " << name << " score=" << d.score << " " << action_name(d.action.type);
        if (d.action.type == ActionType::Expand || d.action.type == ActionType::Develop ||
            d.action.type == ActionType::Fortify) {
            os << " " << d.action.target;
        }
        if (d.action.other != kUnowned) {
            os << " other=" << static_cast<int>(d.action.other);
        }
        os << "  (" << d.reason << ")\n";
    }
    return os.str();
}

}  // namespace xtgame
