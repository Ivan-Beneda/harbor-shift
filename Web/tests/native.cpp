#include "../../Source/HarborShift/Yard.h"
#include <iostream>
#include <cassert>

// Fold the complete optimal path and all undo frames for 64 seeds per shift.
// Never iterate over std::unordered_map, whose order differs between compilers.
int main() {
    Harbor::Shift game;
    for (int level = 0; level < static_cast<int>(Harbor::Schedule.size()); ++level) {
        std::uint32_t hash = 2166136261u;
        const auto mix = [&](int v) { hash = (hash ^ static_cast<std::uint32_t>(v)) * 16777619u; };
        const auto frame = [&] {
            const auto& board = game.Board();
            for (int b = 0; b < board.Bays(); ++b)
                for (int h = 0; h < board.Depth; ++h) mix(board.At(game.State,b,h));
            mix(game.Turns());
            mix(game.Hint().Distance);
        };
        for (unsigned seed = 0; seed < 64; ++seed) {
            game.Load(level,seed);
            frame();
            while (!game.Done()) {
                const Harbor::Move m = game.Hint().Next;
                mix((m.From+1)*10+m.To+1);
                if (!game.Lift(m)) return 1;
                frame();
            }
            if (game.Turns()!=game.Par) return 2;
            while (game.Turns()) {
                const auto m = game.Undo();
                mix((m.From+1)*10+m.To+1);
                frame();
            }
            if (game.Start!=game.State) return 3;
        }
        std::cout << level+1 << ' ' << game.Par << ' ' << hash << '\n';
    }
}
