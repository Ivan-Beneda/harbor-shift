#include "../Source/HarborShift/Yard.h"
#include <cassert>
#include <iostream>
#include <set>

int main()
{
    using namespace Harbor;
    Shift Game;
    std::size_t States = 0;
    std::size_t Moves = 0;
    std::set<std::pair<int, Word>> Unique;
    for (int I = 0; I < static_cast<int>(Schedule.size()); ++I)
    {
        Game.Load(I);
        const Rules& B = Game.Board();
        if (I % 3 == 0)
        {
            for (const auto& [State, Advice] : Game.Map.Solution)
            {
                ++States;
                std::array<int, 5> Counts{};
                for (int A = 0; A < B.Bays(); ++A)
                {
                    for (int H = 0; H < B.Depth; ++H)
                    {
                        const int Color = B.At(State, A, H);
                        assert(Color >= 0 && Color <= B.Colors);
                        assert((H < B.Height(State,A)) == (Color > 0));
                        ++Counts[Color];
                    }
                    for (int C = 0; C < B.Bays(); ++C)
                    {
                        const Move M{A, C};
                        const Word NextState = B.Apply(State, M);
                        if (NextState == State) continue;
                        ++Moves;
                        assert(B.Apply(NextState, M.Inverse()) == State);
                        const int D = Game.Map.Hint(NextState).Distance;
                        assert(D >= 0 && std::abs(D - Advice.Distance) <= 1);
                    }
                }
                for (int A = 0; A <= B.Colors; ++A) assert(Counts[A] == B.Depth);
                if (State == B.Goal()) assert(!Advice.Next.Valid() && Advice.Distance == 0);
                else assert(Game.Map.Hint(B.Apply(State, Advice.Next)).Distance == Advice.Distance - 1);
            }
        }
        assert(Unique.insert({I / 3, Game.Start}).second);
        assert(!Game.Lift({-1, 0}) && !Game.Lift({0,0}) && !Game.Lift({0, B.Bays()}));
        assert(!Game.Undo().Valid() && Game.State == Game.Start);
        const int Par = Game.Par;
        assert(Par > 0);
        std::cout << "Shift " << I+1 << " par " << Par << " / " << Game.Map.Layers.size()-1 << '\n';
        while (!Game.Done())
        {
            assert(Game.Hint().Distance + Game.Turns() == Par);
            assert(Game.Lift(Game.Hint().Next));
        }
        assert(Game.Turns() == Par && !Game.Lift({0,B.Colors}));
        while (Game.Turns()) assert(Game.Undo().Valid());
        assert(Game.Start == Game.State);
        Game.Lift(Game.Hint().Next);
        Game.Reset();
        assert(Game.State == Game.Start && Game.Turns() == 0);
    }
    std::cout << States << " reachable states, " << Moves << " reversible moves verified.\n";
}
