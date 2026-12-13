#include "../Source/HarborShift/Yard.h"
#include "../Source/HarborShift/Logbook.h"
#include <cassert>
#include <iostream>
#include <set>

void CheckLogbook()
{
    using namespace Harbor;
    Logbook Book;
    Shift Game;
    Book.Start(Game, 2);
    const Word Original = Game.Start;
    assert(!Book.Visit(Game, 2) && !Book.Visit(Game, -1) && !Book.Visit(Game, Logbook::Count));
    assert(!Book.Record(Game) && !Book.InProgress(Game, 2));
    assert(Game.Lift(Game.Hint().Next));
    const Word Parked = Game.State;
    Book.ToggleDemo(Game);
    assert(Book.Demonstrating && Game.Start == Original && !Game.Turns());
    while (!Game.Done()) assert(Game.Lift(Game.Hint().Next));
    assert(!Book.Record(Game) && Book.InProgress(Game, 2));
    Book.ToggleDemo(Game);
    assert(!Book.Demonstrating && Game.State == Parked && Game.Turns() == 1);

    assert(Book.Visit(Game, 8));
    Book.Start(Game, 8, 3);
    const Word Shuffled = Game.Start;
    assert(Game.Lift(Game.Hint().Next));
    Book.ToggleDemo(Game);
    assert(Game.Lift(Game.Hint().Next));
    assert(Game.Lift(Game.Hint().Next));
    assert(Book.Visit(Game, 2)); // Switch away mid-demo.
    assert(Game.State == Parked && Game.Undo().Valid() && Game.State == Original);
    assert(Book.InProgress(Game, 8) && !Book.InProgress(Game, 2));
    assert(Book.Visit(Game, 8) && Game.Turns() == 1 && Game.Start == Shuffled && Book.Variation == 3);
    while (!Game.Done()) assert(Game.Lift(Game.Hint().Next));
    assert(!Book.Record(Game) && Book.Finished() == 0);

    for (int I=0; I<Logbook::Count; ++I)
    {
        Book.Start(Game, I);
        if (I != 0)
        {
            const Move Out = Game.Hint().Next;
            assert(Game.Lift(Out) && Game.Lift(Out.Inverse()));
            while (!Game.Done()) assert(Game.Lift(Game.Hint().Next));
            assert(Book.Record(Game) && Book.Best[I] == Game.Par + 2);
            assert(Book.Finished() == I+1 && Book.Finished(true) == I);
            Book.Start(Game, I);
        }
        while (!Game.Done()) assert(Game.Lift(Game.Hint().Next));
        assert(Book.Record(Game) && Book.Best[I] == Game.Par);
        assert(!Book.Record(Game) && Book.Finished(true) == I+1);
        assert(Book.Visit(Game, (I+1)%Logbook::Count) && !Book.InProgress(Game, I));
        assert(Book.Visit(Game, I) && Game.Turns() == 0);
    }
    std::cout << "12 logbook records, shuffled shifts, resume, demo and undo verified.\n";
}

int main()
{
    CheckLogbook();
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
