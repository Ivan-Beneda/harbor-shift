// The same Shift and Chart that power the Unreal build, behind a small C ABI.
#include "../../Source/HarborShift/Yard.h"
#include <emscripten/emscripten.h>

namespace {
Harbor::Shift game;
bool loaded = false;
constexpr int limit = 256;
int encode(Harbor::Move m) { return m.Valid() ? (m.From + 1) * 10 + m.To + 1 : 0; }
}
extern "C" {
EMSCRIPTEN_KEEPALIVE int shifts() { return static_cast<int>(Harbor::Schedule.size()); }

EMSCRIPTEN_KEEPALIVE int openShift(int level, unsigned variant) {
    if (level < 1 || level > shifts() || variant > 65535) return 0;
    game.Load(level - 1, variant);
    loaded = true;
    return game.Par;
}

EMSCRIPTEN_KEEPALIVE int openBalance(int level) {
    if (level < 1 || level > shifts()) return 0;
    game.LoadBalance(level - 1);
    loaded = true;
    return game.Par;
}
EMSCRIPTEN_KEEPALIVE int balancePar(int level) {
    return level >= 1 && level <= shifts() ? Harbor::Assignments[level - 1].Par : 0;
}
EMSCRIPTEN_KEEPALIVE int notch() { return game.Balance ? game.Notch : -1; }
EMSCRIPTEN_KEEPALIVE int target() {
    return game.Balance ? Harbor::Assignments[game.Level].Target : -1;
}
EMSCRIPTEN_KEEPALIVE int sorted() { return loaded && game.Sorted(); }
EMSCRIPTEN_KEEPALIVE int afterLift(int from, int to) {
    return loaded ? game.AfterLift({from, to}) : -1;
}
EMSCRIPTEN_KEEPALIVE int bays() { return loaded ? game.Board().Bays() : 0; }
EMSCRIPTEN_KEEPALIVE int depth() { return game.Board().Depth; }
EMSCRIPTEN_KEEPALIVE int par() { return game.Par; }
EMSCRIPTEN_KEEPALIVE int turns() { return game.Turns(); }
EMSCRIPTEN_KEEPALIVE int capacity() { return limit; }
EMSCRIPTEN_KEEPALIVE int solved() { return loaded && game.Done(); }
EMSCRIPTEN_KEEPALIVE int remaining() { return loaded ? game.Hint().Distance : -1; }
EMSCRIPTEN_KEEPALIVE int hint() { return loaded ? encode(game.Hint().Next) : 0; }
EMSCRIPTEN_KEEPALIVE int cell(int bay, int layer) {
    return loaded ? game.Board().At(game.State, bay, layer) : 0;
}
EMSCRIPTEN_KEEPALIVE int moveCargo(int from, int to) {
    return loaded && turns() < limit && game.Lift({from, to});
}
EMSCRIPTEN_KEEPALIVE int undo() { return loaded ? encode(game.Undo()) : 0; }
EMSCRIPTEN_KEEPALIVE void restart() { if (loaded) game.Reset(); }
EMSCRIPTEN_KEEPALIVE int reachable() {
    return static_cast<int>(game.Map.Solution.size());
}
}
