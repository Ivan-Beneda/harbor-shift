#pragma once

#include "Yard.h"

namespace Harbor
{
// Each slot keeps the route, not a second solver or a second copy of the
// board. Restoring it through Shift::Lift keeps undo and first moves identical.
class Logbook
{
    struct Bookmark
    {
        unsigned Variation = 0;
        std::vector<Move> Steps;
    };
    std::array<Bookmark, Schedule.size()> Slots{};

    void Park(const Shift& Game)
    {
        if (Demonstrating) return;
        auto& Slot = Slots[Game.Level];
        Slot.Variation = Variation;
        Slot.Steps.clear();
        if (!Game.Done()) Slot.Steps = Game.History;
    }

    void Resume(Shift& Game, int Index)
    {
        const auto& Slot = Slots[Index];
        Variation = Slot.Variation;
        Game.Load(Index, Variation);
        for (const Move M : Slot.Steps) Game.Lift(M);
        Demonstrating = false;
    }

public:
    static constexpr int Count = static_cast<int>(Schedule.size());
    std::array<int, Schedule.size()> Best{};
    unsigned Variation = 0;
    bool Demonstrating = false;

    bool InProgress(const Shift& Game, int Index) const
    {
        if (Index < 0 || Index >= Count) return false;
        if (Index == Game.Level && !Demonstrating) return Game.Turns() != 0 && !Game.Done();
        return !Slots[Index].Steps.empty();
    }

    int Finished(bool AtPar = false) const
    {
        int N = 0;
        for (int I = 0; I < Count; ++I)
            if (Best[I] > 0 && (!AtPar || Best[I] == Schedule[I].Minimum)) ++N;
        return N;
    }

    void Start(Shift& Game, int Index, unsigned Layout = 0)
    {
        if (Index < 0 || Index >= Count) return;
        Demonstrating = false;
        Slots[Index] = {};
        Variation = Layout;
        Game.Load(Index, Variation);
    }

    bool Visit(Shift& Game, int Index)
    {
        if (Index < 0 || Index >= Count || Index == Game.Level) return false;
        Park(Game);
        Resume(Game, Index);
        return true;
    }

    void ToggleDemo(Shift& Game)
    {
        if (Demonstrating) Resume(Game, Game.Level);
        else
        {
            Park(Game);
            Demonstrating = true;
            Game.Reset();
        }
    }

    bool Record(const Shift& Game)
    {
        if (Demonstrating || Variation || !Game.Done() || Game.Turns() == 0) return false;
        int& Score = Best[Game.Level];
        if (Score > 0 && Score <= Game.Turns()) return false;
        Score = Game.Turns();
        return true;
    }
};
}
