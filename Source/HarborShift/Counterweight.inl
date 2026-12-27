// Included from Yard.h after the common chart. Nothing here depends on a renderer.
// The winch has seven stops. One lift moves the weight by the stripe count
// of the top box, irrespective of how many bays the crane crosses.
struct Assignment
{
    int Layer;
    int Position;
    int Initial;
    int Target;
    int Par;
};

inline constexpr std::array<Assignment, Schedule.size()> Assignments{{
    // Unweighted BFS layer, row in layer, starting notch, target, optimal lifts.
    { 2,    4, 5, 2,  2}, { 3,    0, 5, 2,  5}, { 0,    0, 5, 2,  6},
    { 4,   37, 1, 3,  7}, { 6,   93, 0, 3,  9}, { 8,  124, 6, 3, 11},
    { 6,  410, 2, 1,  9}, { 8, 1555, 5, 1, 12}, {11, 4568, 5, 1, 16},
    { 7, 2675, 3, 2, 12}, {10, 7478, 3, 2, 16}, {13,  623, 5, 2, 21}
}};

class Counterweight
{
    static constexpr int Stops = 7;

    struct Route
    {
        std::int16_t Distance = -1;
        std::int8_t From = -1;
        std::int8_t To = -1;
    };
    struct Edge
    {
        int Row;
        std::int8_t Change;
        std::int8_t From;
        std::int8_t To;
    };
    std::vector<Route> Routes;
    Rules Cached{0, 0};
    int Target = -1;

public:
    static constexpr int MaxNotch = Stops - 1;
    static constexpr bool Fits(int N) { return N >= 0 && N < Stops; }
    static int Delta(const Rules& R, Word State, Move M)
    {
        const int Bars = R.At(State, M.From, R.Height(State, M.From) - 1);
        return M.From < M.To ? Bars : -Bars;
    }

    // Expand the reversible edges once per ordinary yard. Each edge has a
    // signed winch change. The reverse lift moves the very same container
    // in the opposite direction, restoring both cargo and counterweight.
    // BFS from (sorted quay, target stop) therefore gives exact hints even
    // for a sorted quay whose counterweight still needs adjusting.
    void Prepare(const Chart& Map, int Goal)
    {
        const auto& R = Map.Board;
        if (Cached.Colors == R.Colors && Cached.Depth == R.Depth && Target == Goal) return;
        Cached = R;
        Target = Goal;
        const int Count = static_cast<int>(Map.Solution.size());
        std::vector<int> First;
        First.reserve(Count + 1);
        std::vector<Edge> Edges;
        Edges.reserve(Count * 8);
        for (const auto& Layer : Map.Layers)
        for (const Word State : Layer)
        {
            First.push_back(static_cast<int>(Edges.size()));
            for (std::int8_t I = 0; I < R.Bays(); ++I)
            for (std::int8_t J = 0; J < R.Bays(); ++J)
            {
                const Move M{I, J};
                const Word Other = R.Apply(State, M);
                if (Other == State) continue;
                Edges.push_back({Map.Hint(Other).Id * Stops,
                    static_cast<std::int8_t>(Delta(R, State, M)), I, J});
            }
        }
        First.push_back(static_cast<int>(Edges.size()));

        Routes.assign(Count * Stops, {});
        std::vector<int> Queue;
        Queue.reserve(Count * Stops);
        Queue.push_back(Target); // The goal is row zero.
        Routes[Target].Distance = 0;
        for (std::size_t I = 0; I < Queue.size(); ++I)
        {
            const int Key = Queue[I];
            const int Row = Key / Stops;
            for (int J = First[Row]; J < First[Row + 1]; ++J)
            {
                const auto& E = Edges[J];
                const int N = Key % Stops + E.Change;
                if (!Fits(N)) continue;
                const int Next = E.Row + N;
                if (Routes[Next].Distance >= 0) continue;
                Routes[Next] = {static_cast<std::int16_t>(Routes[Key].Distance + 1), E.To, E.From};
                Queue.push_back(Next);
            }
        }
    }

    Step Hint(int Row, int N) const
    {
        if (!Fits(N) || Row < 0 || Row >= static_cast<int>(Routes.size()) / Stops) return {{}, -1};
        const auto& RouteToGoal = Routes[Row * Stops + N];
        return {{RouteToGoal.From, RouteToGoal.To}, RouteToGoal.Distance, Row};
    }
};
