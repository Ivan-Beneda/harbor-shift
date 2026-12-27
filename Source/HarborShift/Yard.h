#pragma once

// The puzzle is independent of Unreal. One container occupies three bits.
#include <array>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace Harbor
{
using Word = std::uint64_t;
struct Move
{
    int From = -1;
    int To = -1;
    bool Valid() const { return From >= 0 && To >= 0 && To != From; }
    Move Inverse() const { return {To, From}; }
};
struct Rules
{
    int Colors;
    int Depth;
    int Bays() const { return Colors + 1; }
    bool IsBay(int I) const { return I >= 0 && I < Bays(); }
    int Offset(int Bay, int Layer) const { return (Bay * Depth + Layer) * 3; }
    int At(Word State, int Bay, int Layer) const
    {
        if (!IsBay(Bay) || Layer < 0 || Layer >= Depth) return 0;
        return static_cast<int>((State >> Offset(Bay, Layer)) & 7);
    }
    int Height(Word State, int Bay) const
    {
        int H = 0;
        while (H < Depth && At(State, Bay, H)) ++H;
        return H;
    }
    Word Goal() const
    {
        Word State = 0;
        for (int I = 0; I < Colors; ++I)
            for (int J = 0; J < Depth; ++J)
                State |= Word(I + 1) << Offset(I, J);
        return State;
    }
    Word Apply(Word State, Move M) const
    {
        if (!M.Valid() || !IsBay(M.From) || !IsBay(M.To)) return State;
        const int HeightFrom = Height(State, M.From);
        const int HeightTo = Height(State, M.To);
        if (!HeightFrom || HeightTo >= Depth) return State;
        const Word Color = At(State, M.From, HeightFrom - 1);
        State &= ~(Word(7) << Offset(M.From, HeightFrom - 1));
        return State | (Color << Offset(M.To, HeightTo));
    }
};

struct Step
{
    Move Next;
    int Distance;
    int Id = -1; // Dense chart index in deterministic BFS order.
};

struct Chart
{
    Rules Board{0, 0};
    std::unordered_map<Word, Step> Solution;
    std::vector<std::vector<Word>> Layers;

    // A legal lift always has a legal inverse. One breadth-first traversal from
    // the goal supplies exact distances and a next move for every reachable yard.
    void Prepare(Rules R)
    {
        if (R.Colors == Board.Colors && R.Depth == Board.Depth) return;
        Board = R;
        Solution.clear();
        Layers.clear();
        Layers.push_back({Board.Goal()});
        Solution.emplace(Board.Goal(), Step{Move{}, 0, 0});
        for (int D = 0; D < static_cast<int>(Layers.size()); ++D)
        {
            std::vector<Word> Further;
            for (const Word State : Layers[D])
            {
                for (int I = 0; I < Board.Bays(); ++I)
                for (int J = 0; J < Board.Bays(); ++J)
                {
                    const Move M{I, J};
                    const Word Other = Board.Apply(State, M);
                    if (Other == State) continue;
                    if (Solution.emplace(Other, Step{M.Inverse(), D + 1, static_cast<int>(Solution.size())}).second)
                        Further.push_back(Other);
                }
            }
            if (!Further.empty()) Layers.push_back(std::move(Further));
        }
    }

    Step Hint(Word State) const
    {
        const auto It = Solution.find(State);
        return It == Solution.end() ? Step{Move{}, -1} : It->second;
    }
};

struct Stage { int Colors; int Depth; int Minimum; unsigned Seed; };
inline constexpr std::array<Stage, 12> Schedule{{
    {2,2,1,1}, {2,2,3,9}, {2,2,5,14},
    {3,2,4,36}, {3,2,6,56}, {3,2,8,2},
    {3,3,6,107}, {3,3,8,32}, {3,3,11,45},
    {4,2,7,10}, {4,2,10,120}, {4,2,13,19}
}};

#include "Counterweight.inl"

class Shift
{
public:
    Chart Map;
    Word State = 0;
    Word Start = 0;
    int Level = 0;
    int Par = 0;
    std::vector<Move> History;
    Counterweight ChartWithWeight;
    bool Balance = false;
    int Notch = 0;

    void Load(int Index, unsigned Variation = 0)
    {
        if (Index < 0 || Index >= static_cast<int>(Schedule.size())) return;
        Balance = false;
        Level = Index;
        const Stage S = Schedule[Index];
        Map.Prepare({S.Colors, S.Depth});
        Par = S.Minimum < static_cast<int>(Map.Layers.size()) ?
            S.Minimum : static_cast<int>(Map.Layers.size()) - 1;
        const auto& Choices = Map.Layers[Par];
        Start = Choices[(S.Seed + Variation * 2371u) % Choices.size()];
        Reset();
    }
    void LoadBalance(int Index)
    {
        if (Index < 0 || Index >= static_cast<int>(Assignments.size())) return;
        Level = Index;
        Balance = true;
        const auto& S = Schedule[Level];
        Map.Prepare({S.Colors, S.Depth});
        const auto& A = Assignments[Level];
        ChartWithWeight.Prepare(Map, A.Target);
        Start = Map.Layers[A.Layer][A.Position];
        Reset();
        Par = Hint().Distance;
    }
    const Rules& Board() const { return Map.Board; }
    Step Hint() const
    {
        const auto Plain = Map.Hint(State);
        return Balance ? ChartWithWeight.Hint(Plain.Id, Notch) : Plain;
    }
    bool Sorted() const { return State == Board().Goal(); }
    bool Done() const { return Sorted() && (!Balance || Notch == Assignments[Level].Target); }
    int Preview(Move M) const { return Notch + (Balance ? Counterweight::Delta(Board(), State, M) : 0); }
    // Read-only route preview. A legal lift returns the exact distance
    // left afterwards. An invalid lift never spends a turn or touches undo.
    int AfterLift(Move M) const
    {
        if (Done()) return -1;
        const Word After = Board().Apply(State, M);
        if (After == State) return -1;
        const auto StepAfter = Map.Hint(After);
        return Balance ? ChartWithWeight.Hint(StepAfter.Id, Preview(M)).Distance : StepAfter.Distance;
    }
    int Turns() const { return static_cast<int>(History.size()); }
    void Reset()
    {
        State = Start;
        History.clear();
        Notch = Balance ? Assignments[Level].Initial : 0;
    }
    bool Lift(Move M)
    {
        if (Done()) return false;
        const Word After = Board().Apply(State, M);
        if (After == State || !Counterweight::Fits(Preview(M))) return false;
        Notch = Preview(M);
        History.push_back(M);
        State = After;
        return true;
    }
    Move Undo()
    {
        if (History.empty()) return {};
        const Move Return = History.back().Inverse();
        History.pop_back();
        Notch = Preview(Return);
        State = Board().Apply(State, Return);
        return Return;
    }
};
}
