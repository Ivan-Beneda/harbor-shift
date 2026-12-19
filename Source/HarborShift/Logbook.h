#pragma once

#include "NightWatch.h"
#include <utility>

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
        Variation = Night ? Watches[Index].Variation : Slot.Variation;
        Game.Load(Index, Variation);
        for (const Move M : Slot.Steps) Game.Lift(M);
        Demonstrating = false;
    }

public:
    static constexpr int Count = static_cast<int>(Schedule.size());
    std::array<int, Schedule.size()> Best{};
    unsigned Variation = 0;
    bool Demonstrating = false;
    bool Night = false;

    // Each edition has twelve in-memory slots. The active chart stays in
    // Game. The night log never reads or writes the daytime settings.
    void SwitchWatch(Shift& Game, Logbook& Other)
    {
        Park(Game);
        const int Level = Game.Level;
        Other.Night = !Night;
        std::swap(*this, Other);
        Resume(Game, Level);
    }

    int Blocked(const Shift& Game) const
    {
        return Night ? Watches[Game.Level].Closed(Game.Turns()) : -1;
    }

    Move Suggest(const Shift& Game) const
    {
        return Night ? NightHint(Game) : Game.Hint().Next;
    }

    bool Lift(Shift& Game, Move M) const
    {
        if (Night)
        {
            const int Block = Blocked(Game);
            if (Block < 0 || M.From == Block || M.To == Block) return false;
        }
        return Game.Lift(M);
    }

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
        Variation = Night ? Watches[Index].Variation : Layout;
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
        if (Demonstrating || (!Night && Variation) || !Game.Done() || Game.Turns() == 0) return false;
        if (Night && Game.Turns() != Game.Par) return false;
        int& Score = Best[Game.Level];
        if (Score > 0 && Score <= Game.Turns()) return false;
        Score = Game.Turns();
        return true;
    }
};
}
