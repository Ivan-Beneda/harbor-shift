#pragma once

#include "NightWatch.h"
#include <utility>
#include <string>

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
        auto& Slot = Slots[Index];
        Variation = Night ? Watches[Index].Variation : Slot.Variation;
        if (Balance) Game.LoadBalance(Index);
        else Game.Load(Index, Variation);
        Demonstrating = false;
        // A saved route must be legal from the original layout, with every
        // closure and rail limit enforced. A solved route is never a bookmark.
        for (const Move M : Slot.Steps)
        {
            if (Lift(Game, M) && !Game.Done() && (!Night || Suggest(Game).Valid() || Game.Turns() == static_cast<int>(Slot.Steps.size()))) continue;
            Slot.Steps.clear();
            Game.Reset();
            break;
        }
    }

public:
    static constexpr int Count = static_cast<int>(Schedule.size());
    std::array<int, Schedule.size()> Best{};
    unsigned Variation = 0;
    bool Demonstrating = false;
    bool Night = false;
    bool Balance = false;

    // Each service has a separate session log. Swapping the active one
    // avoids duplicating the charts and preserves bookmarks during a demo.
    void SwitchTo(Shift& Game, Logbook& Other)
    {
        Park(Game);
        const int Level = Game.Level;
        std::swap(*this, Other);
        Resume(Game, Level);
    }

    void SwitchWatch(Shift& Game, Logbook& Other)
    {
        Other.Night = !Night;
        SwitchTo(Game, Other);
    }

    int Minimum(int I) const
    {
        return Balance ? Assignments[I].Par : Schedule[I].Minimum;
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

    // Persist only small text inputs. Rebuild derived states on first visit.
    std::string Snapshot(const Shift& Game, int Index, bool Active) const
    {
        const auto& Slot = Slots[Index];
        const bool Live = Active && Index == Game.Level && !Demonstrating;
        const auto& Route = Live ? Game.History : Slot.Steps;
        const unsigned Layout = (Balance || Night) ? 0u : (Live ? Variation : Slot.Variation);
        if ((Live && Game.Done()) || Route.size() > 4096 || Layout > 65535) return {};
        if (Route.empty() && Layout == 0) return {};
        std::string Text = std::to_string(Layout) + "/";
        for (Move M : Route)
        {
            Text += static_cast<char>('1' + M.From);
            Text += static_cast<char>('1' + M.To);
        }
        return Text;
    }

    bool Import(int Index, std::string_view Text)
    {
        if (Index < 0 || Index >= Count || Text.size() > 8198) return false;
        if (Text.empty()) { Slots[Index] = {}; return true; }
        const auto Split = Text.find('/');
        if (Split == std::string_view::npos || Split == 0 || Split > 5) return false;
        Bookmark NewSlot;
        for (char C : Text.substr(0, Split))
        {
            if (C < '0' || C > '9') return false;
            NewSlot.Variation = NewSlot.Variation * 10u + (C - '0');
        }
        if (NewSlot.Variation > 65535 || ((Night || Balance) && NewSlot.Variation)) return false;
        Text.remove_prefix(Split + 1);
        if (Text.size() % 2 || Text.size() > 8192 || (Night && Text.size() > Watches[Index].Signals.size() * 2)) return false;
        while (!Text.empty())
        {
            const Move M{Text[0] - '1', Text[1] - '1'};
            if (!M.Valid() || M.From > Schedule[Index].Colors || M.To > Schedule[Index].Colors) return false;
            NewSlot.Steps.push_back(M);
            Text.remove_prefix(2);
        }
        Slots[Index] = std::move(NewSlot);
        return true;
    }

    void Restore(Shift& Game, int Index)
    {
        if (Index >= 0 && Index < Count) Resume(Game, Index);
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
            if (Best[I] > 0 && (!AtPar || Best[I] == Minimum(I))) ++N;
        return N;
    }

    void Start(Shift& Game, int Index, unsigned Layout = 0)
    {
        if (Index < 0 || Index >= Count) return;
        Demonstrating = false;
        Slots[Index] = {};
        Variation = Night ? Watches[Index].Variation : Balance ? 0u : Layout;
        if (Balance) Game.LoadBalance(Index);
        else Game.Load(Index, Variation);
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
