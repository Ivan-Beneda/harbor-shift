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

void CheckNight()
{
    using namespace Harbor;
    Logbook Book;
    Logbook Other;
    Shift Game;
    Book.Start(Game, 8, 41);
    assert(Book.Lift(Game, Game.Hint().Next));
    const Word Day = Game.State;
    Book.SwitchWatch(Game, Other);
    assert(Book.Night && !Other.Night && Book.Variation == Watches[8].Variation);
    assert(Book.Lift(Game, Book.Suggest(Game)));
    const Word Night = Game.State;
    Book.ToggleDemo(Game);
    assert(Book.Lift(Game, Book.Suggest(Game)));
    Book.SwitchWatch(Game, Other);
    assert(!Book.Night && Game.State == Day && Game.Turns() == 1 && Book.Variation == 41);
    Book.SwitchWatch(Game, Other);
    assert(!Book.Demonstrating && Game.State == Night && Game.Turns() == 1);

    // Independent fixtures let the JavaScript test compare every named lift.
    constexpr std::string_view Paths[] = {
        "31",
        "213132",
        "1321213232",
        "21321341",
        "141421314243",
        "3413123131234342",
        "132312434141",
        "1321313213424341",
        "1321212312121231434141",
        "43234234531451",
        "13414124142142325453",
        "15152121323213414324325354"
    };
    int Rejected = 0, Traps = 0, Lifts = 0;
    for (int I=0; I<Logbook::Count; ++I)
    {
        Book.Start(Game, I);
        const Word Start = Game.Start;
        Game.Load(I);
        assert(Start != Game.Start);
        Book.Start(Game, I);
        assert(Game.Start == Start);
        while (!Game.Done())
        {
            const Word Before = Game.State;
            const int Block = Book.Blocked(Game);
            assert(Game.Board().IsBay(Block));
            const Move Hint = Book.Suggest(Game);
            assert(Hint.Valid() && Hint.From != Block && Hint.To != Block);
            assert(Hint.From == Paths[I][Game.Turns() * 2] - '1');
            assert(Hint.To == Paths[I][Game.Turns() * 2 + 1] - '1');
            for (int A=0; A<Game.Board().Bays(); ++A)
            for (int B=0; B<Game.Board().Bays(); ++B)
            {
                const Move M{A, B};
                if (Game.Board().Apply(Before, M) == Before) continue;
                if (A == Block || B == Block)
                {
                    assert(!Book.Lift(Game, M) && Game.State == Before);
                    ++Rejected;
                }
                else
                {
                    assert(Book.Lift(Game, M));
                    if (!Game.Done() && !Book.Suggest(Game).Valid()) ++Traps;
                    assert(Game.Undo().Valid() && Game.State == Before && Book.Blocked(Game) == Block);
                }
            }
            assert(Book.Lift(Game, Hint));
            ++Lifts;
        }
        assert(Game.Turns() == Game.Par && Book.Blocked(Game) == -1 && Book.Record(Game));
        while (Game.Turns()) assert(Game.Undo().Valid());
        assert(Game.State == Start);
    }
    assert(Book.Finished(true) == 12 && Other.Finished() == 0 && Traps && Rejected);
    std::cout << "Night watch verified " << Lifts << " lifts, " << Rejected
        << " closures and " << Traps << " recoverable detours.\n";
}

void CheckCounterweight()
{
    using namespace Harbor;
    // The WebAssembly suite follows these same independently recorded routes.
    constexpr std::string_view Trips[] = {
        "3132",
        "3213213231",
        "132132132132",
        "23413423124142",
        "234234321341132142",
        "4341242432321341132142",
        "234234312323414242",
        "432414321431314323431241",
        "43141421212342123231341341234243",
        "245251253235431421235252",
        "34513543134134535415153121235252",
        "354335431421142142124124321421321343145151"
    };
    Shift G;
    Logbook Day;
    Logbook Book;
    Book.Balance = true;
    Book.Start(G, 1);
    const Word Original = G.Start;
    assert(!Book.Lift(G, {0, 1}) && G.Notch == 5 && G.Turns() == 0); // Above the rail.
    assert(Book.Lift(G, {2, 1}) && G.Notch == 4);
    Book.ToggleDemo(G);
    assert(Book.Lift(G, Book.Suggest(G)));
    Book.SwitchTo(G, Day);
    assert(!G.Balance && !Book.Balance && Day.Balance);
    Book.SwitchTo(G, Day);
    assert(G.Balance && G.Notch == 4 && G.Turns() == 1 && !Book.Demonstrating);
    assert(G.Undo().Valid() && G.State == Original && G.Notch == 5);
    int Reachable = 0, Transitions = 0, Limits = 0, Lifts = 0, Unreachable = 0;
    for (int I = 0; I < Logbook::Count; ++I)
    {
        Book.Start(G, I);
        const auto& A = Assignments[I];
        assert(G.Par == A.Par && G.Map.Hint(G.Start).Distance == A.Layer);
        assert(G.Notch == A.Initial && !G.Done() && G.Sorted() == (I == 2));
        if (I % 3 == 0)
        {
            // Validate the Bellman conditions across the entire component.
            // Every non-terminal row needs a descending edge. No legal edge
            // may shorten its known distance by more than one.
            const auto& B = G.Board();
            for (const auto& [State, Advice] : G.Map.Solution)
            for (int N = 0; N <= Counterweight::MaxNotch; ++N)
            {
                const auto From = G.ChartWithWeight.Hint(Advice.Id, N);
                if (From.Distance < 0) { ++Unreachable; continue; }
                ++Reachable;
                bool Descends = false;
                for (int X = 0; X < B.Bays(); ++X)
                for (int Y = 0; Y < B.Bays(); ++Y)
                {
                    const Move M{X, Y};
                    const Word Other = B.Apply(State, M);
                    if (Other == State) continue;
                    const int Then = N + (Y > X ? 1 : -1) * B.At(State, X, B.Height(State, X) - 1);
                    const auto To = G.ChartWithWeight.Hint(G.Map.Hint(Other).Id, Then);
                    if (Then < 0 || Then > 6) { assert(To.Distance < 0); ++Limits; continue; }
                    ++Transitions;
                    assert(Then + Counterweight::Delta(B, Other, M.Inverse()) == N);
                    assert(To.Distance >= 0 && std::abs(From.Distance - To.Distance) <= 1);
                    if (X == From.Next.From && Y == From.Next.To)
                        Descends = To.Distance == From.Distance - 1;
                }
                if (State == B.Goal() && N == A.Target)
                    assert(!From.Next.Valid() && From.Distance == 0);
                else assert(Descends && From.Distance > 0);
            }
        }
        while (!G.Done())
        {
            const Move M = Book.Suggest(G);
            assert(M.From + '1' == Trips[I][2 * G.Turns()]);
            assert(M.To + '1' == Trips[I][2 * G.Turns() + 1]);
            assert(G.AfterLift(M) == G.Par - G.Turns() - 1);
            const int Notch = G.Notch;
            const Word Before = G.State;
            assert(Book.Lift(G, M) && G.Notch != Notch);
            assert(G.Undo().Valid() && G.Notch == Notch && G.State == Before);
            assert(Book.Lift(G, M));
            ++Lifts;
        }
        assert(G.Turns() == A.Par && G.Notch == A.Target && G.Sorted() && Book.Record(G));
        assert(!Book.Lift(G, {0, G.Board().Colors}));
        while (G.Turns()) assert(G.Undo().Valid());
        assert(G.State == G.Start && G.Notch == A.Initial);
        assert(Book.Lift(G, Book.Suggest(G)));
        G.Reset();
        assert(G.Notch == A.Initial && G.Turns() == 0);
    }
    assert(Book.Finished(true) == 12 && Day.Finished() == 0);
    std::cout << "Counterweight verified " << Lifts << " lifts, " << Reachable
        << " reachable pairs, " << Unreachable << " excluded, " << Transitions
        << " directed lifts and " << Limits << " out-of-range candidates.\n";
}

void CheckProfile()
{
    using namespace Harbor;
    Logbook A, B;
    Shift G;
    A.Start(G, 10, 95);
    assert(A.Lift(G, A.Suggest(G)));
    const Word Saved = G.State;
    const auto Day = A.Snapshot(G, 10, true);
    assert(Day.find("95/") == 0);
    A.ToggleDemo(G);
    assert(A.Lift(G,A.Suggest(G)));
    assert(A.Snapshot(G, 10, true) == Day);
    assert(B.Import(10, Day));
    B.Restore(G, 10);
    assert(B.Variation == 95 && G.State == Saved && G.Undo().Valid());
    for (const char* Bad : {"1", "/", "65536/12", "0/123", "2/00", "0/11", "-1/23", "0/46"})
        assert(!A.Import(10, Bad));
    assert(!A.Import(-1, Day) && !B.Import(12, Day));
    B.Night = true;
    assert(!B.Import(10, Day));
    assert(B.Import(11, "0/12")); // Closed destination.
    B.Restore(G, 11);
    assert(!G.Turns());
    assert(B.Import(11, "0/35")); // A recoverable mistake.
    B.Restore(G, 11);
    assert(G.Turns() == 1 && !B.Suggest(G).Valid() && G.Undo().Valid());
    B.Night = false;
    B.Balance = true;
    assert(B.Import(1, "0/12"));
    B.Restore(G, 1);
    assert(G.Notch == 5 && !G.Turns());
    assert(B.Import(0, "0/3132"));
    B.Restore(G, 0);
    assert(G.Notch == 5 && !G.Turns() && !B.Record(G));
    assert(B.Import(1, "0/3213"));
    B.Restore(G, 1);
    assert(G.Notch == 6 && G.Turns() == 2);
    assert(G.Undo().Valid() && G.Notch == 4 && B.Snapshot(G, 1, true) == "0/32");
    std::cout << "Local profiles verified legal routes, demo isolation, closure recovery and invalid input.\n";
}

int main()
{
    CheckProfile();
    CheckCounterweight();
    CheckLogbook();
    CheckNight();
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
