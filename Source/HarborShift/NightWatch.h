#pragma once

#include "Yard.h"
#include <string_view>

namespace Harbor
{
struct Closure
{
    unsigned Variation;
    std::string_view Signals;

    int Closed(int Turn) const
    {
        if (Turn < 0 || Turn >= static_cast<int>(Signals.size())) return -1;
        return Signals[Turn] - '1';
    }
};

// One timetable feeds the native game and the JavaScript build.
inline constexpr std::array<Closure, Schedule.size()> Watches{{
#define HARBOR_WATCH(N, S) {N, S},
#include "Watch.inc"
#undef HARBOR_WATCH
}};

static_assert([]() constexpr
{
    for (int I = 0; I < static_cast<int>(Schedule.size()); ++I)
    {
        const auto& W = Watches[I];
        if (!W.Variation || static_cast<int>(W.Signals.size()) != Schedule[I].Minimum) return false;
        for (const char C : W.Signals) if (C < '1' || C > '1' + Schedule[I].Colors) return false;
    }
    return true;
}());

// An exact-budget route descends the ordinary BFS by one layer per lift.
// Search only those edges, skipping the closed bay at BOTH ends. A locally
// optimal move may still run into a later closure, so look all the way ahead.
inline Move NightHint(const Chart& Map, const Closure& Watch, Word State, int Turn)
{
    const int Remaining = static_cast<int>(Watch.Signals.size()) - Turn;
    const int Block = Watch.Closed(Turn);
    if (Block < 0 || Map.Hint(State).Distance != Remaining) return {};
    for (int A = 0; A < Map.Board.Bays(); ++A)
    for (int B = 0; B < Map.Board.Bays(); ++B)
    {
        if (A == B || A == Block || B == Block) continue;
        const Move Candidate{A, B};
        const Word After = Map.Board.Apply(State, Candidate);
        if (After == State || Map.Hint(After).Distance != Remaining - 1) continue;
        if (Remaining == 1 || NightHint(Map, Watch, After, Turn + 1).Valid()) return Candidate;
    }
    return {};
}

inline Move NightHint(const Shift& Game)
{
    return NightHint(Game.Map, Watches[Game.Level], Game.State, Game.Turns());
}
}
