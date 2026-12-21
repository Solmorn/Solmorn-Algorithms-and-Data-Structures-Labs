#include <algorithm>
#include <array>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <vector>

constexpr int kWidth = 4;
constexpr int kCellCount = kWidth * kWidth;
constexpr int kTileBits = 4;
constexpr uint64_t kTileMask = (uint64_t{1} << kTileBits) - 1;
constexpr size_t kDirectionCount = 4;
constexpr int kEmptyTile = 0;
constexpr int kInvalidPosition = -1;
constexpr int kInvalidStateId = -1;

enum class Direction : unsigned char { Down, Up, Right, Left, None };
using Board = std::array<int, kCellCount>;

class Puzzle {
public:
    Puzzle() {
        for (int value = 1; value < kCellCount; value++) {
            int finish = value - 1;
            for (int pos = 0; pos < kCellCount; pos++) {
                manhattan[value][pos] = static_cast<unsigned char>(
                    std::abs(pos / kWidth - finish / kWidth) +
                    std::abs(pos % kWidth - finish % kWidth));
            }
        }

        for (int pos = 0; pos < kCellCount; pos++) {
            next_zero[pos].fill(kInvalidPosition);
            int row = pos / kWidth;
            int col = pos % kWidth;
            if (row > 0) next_zero[pos][Index(Direction::Down)] = pos - kWidth;
            if (row < kWidth - 1) next_zero[pos][Index(Direction::Up)] = pos + kWidth;
            if (col > 0) next_zero[pos][Index(Direction::Right)] = pos - 1;
            if (col < kWidth - 1) next_zero[pos][Index(Direction::Left)] = pos + 1;
        }
    }

    static size_t Index(Direction direction) {
        return static_cast<size_t>(direction);
    }

    static Direction Opposite(Direction direction) {
        switch (direction) {
            case Direction::Down: return Direction::Up;
            case Direction::Up: return Direction::Down;
            case Direction::Right: return Direction::Left;
            case Direction::Left: return Direction::Right;
            case Direction::None: return Direction::None;
        }
        return Direction::None;
    }

    static int Tile(uint64_t state, int pos) {
        return static_cast<int>((state >> (pos * kTileBits)) & kTileMask);
    }

    static uint64_t Encode(const Board &board) {
        uint64_t state = 0;
        for (int pos = 0; pos < kCellCount; pos++) {
            state |= static_cast<uint64_t>(board[pos]) << (pos * kTileBits);
        }
        return state;
    }

    static uint64_t FinishState() {
        Board board{};
        for (int pos = 0; pos < kCellCount - 1; pos++) board[pos] = pos + 1;
        return Encode(board);
    }

    static bool IsPuzzleSolvable(const Board &board) {
        int inversions = 0;
        int zero = 0;
        for (int i = 0; i < kCellCount; i++) {
            if (board[i] == kEmptyTile) zero = i;
            for (int j = i + 1; j < kCellCount; j++) {
                if (board[i] != kEmptyTile && board[j] != kEmptyTile && board[i] > board[j]) {
                    inversions++;
                }
            }
        }
        return (inversions + kWidth - zero / kWidth) % 2 != 0;
    }

    int CalculateHeuristic(uint64_t state) const {
        int result = 0;
        for (int pos = 0; pos < kCellCount; pos++) {
            int value = Tile(state, pos);
            if (value != kEmptyTile) result += manhattan[value][pos];
        }
        return result;
    }

    int NextPosition(int zero, Direction direction) const {
        return next_zero[zero][Index(direction)];
    }

    int Distance(int value, int pos) const {
        return manhattan[value][pos];
    }

private:
    std::array<std::array<unsigned char, kCellCount>, kCellCount> manhattan{};
    std::array<std::array<int, kDirectionCount>, kCellCount> next_zero{};
};

class StateTable {
public:
    static constexpr size_t kStateReserve = 524'288;

    StateTable() : hash_table(kInitialTableSize, kInvalidStateId) {
        states.reserve(kStateReserve);
    }

    int AddState(uint64_t state) {
        if ((states.size() + 1) * kLoadDenominator > hash_table.size() * kLoadNumerator) {
            Rehash();
        }

        size_t mask = hash_table.size() - 1;
        size_t pos = HashValue(state) & mask;

        while (hash_table[pos] != kInvalidStateId) {
            int id = hash_table[pos];
            if (states[id] == state) return id;
            pos = (pos + 1) & mask;
        }

        int id = static_cast<int>(states.size());
        hash_table[pos] = id;
        states.push_back(state);
        return id;
    }

    uint64_t GetState(int id) const { return states[id]; }

private:
    static constexpr size_t kInitialTableSize = 1'048'576;
    static constexpr size_t kTableGrowthFactor = 2;
    static constexpr size_t kLoadDenominator = 10;
    static constexpr size_t kLoadNumerator = 7;
    static constexpr int kFirstShift = 30;
    static constexpr int kSecondShift = 27;
    static constexpr int kThirdShift = 31;
    static constexpr uint64_t kFirstMultiplier = 0xbf58476d1ce4e5b9ULL;
    static constexpr uint64_t kSecondMultiplier = 0x94d049bb133111ebULL;

    static uint64_t HashValue(uint64_t value) {
        value ^= value >> kFirstShift;
        value *= kFirstMultiplier;
        value ^= value >> kSecondShift;
        value *= kSecondMultiplier;
        value ^= value >> kThirdShift;
        return value;
    }

    void Rehash() {
        std::vector<int> new_table(hash_table.size() * kTableGrowthFactor, kInvalidStateId);
        size_t mask = new_table.size() - 1;
        for (size_t id = 0; id < states.size(); id++) {
            size_t pos = HashValue(states[id]) & mask;
            while (new_table[pos] != kInvalidStateId) pos = (pos + 1) & mask;
            new_table[pos] = static_cast<int>(id);
        }
        hash_table.swap(new_table);
    }

    std::vector<uint64_t> states;
    std::vector<int> hash_table;
};

struct QueueEntry {
    int vertex;
    size_t priority;
};

// она быстрее
class SearchQueue {
public:
    SearchQueue() : buckets(kInitialQueueSize) {}

    void Push(int vertex, size_t priority) {
        if (priority >= buckets.size()) buckets.resize(priority + kQueueGrowth);
        if (queue_size == 0 || priority < current_priority) current_priority = priority;
        buckets[priority].push_back(vertex);
        queue_size++;
    }

    QueueEntry Pop() {
        while (buckets[current_priority].empty()) current_priority++;

        int vertex = buckets[current_priority].back();
        buckets[current_priority].pop_back();
        queue_size--;
        return {vertex, current_priority};
    }

    bool Empty() const {
        return queue_size == 0;
    }

private:
    static constexpr size_t kInitialQueueSize = 128;
    static constexpr size_t kQueueGrowth = 32;

    std::vector<std::vector<int>> buckets;
    size_t queue_size = 0;
    size_t current_priority = 0;
};

struct SearchResult {
    bool found;
    std::vector<char> path;
};

class AStar {
public:
    static SearchResult Solve(const Puzzle &puzzle, uint64_t start, int start_zero) {
        AStar solver;
        int finish_id = solver.Search(puzzle, start, start_zero);

        if (finish_id == kInvalidStateId) return {false, {}};
        return {true, solver.RestorePath(finish_id)};
    }

private:
    static constexpr int kMoveCost = 1;

    AStar() {
        parent.reserve(StateTable::kStateReserve);
        dist.reserve(StateTable::kStateReserve);
        heuristic.reserve(StateTable::kStateReserve);
        zero.reserve(StateTable::kStateReserve);
        move.reserve(StateTable::kStateReserve);
    }

    int Search(const Puzzle &puzzle, uint64_t start, int start_zero) {
        uint64_t finish = Puzzle::FinishState();
        int start_h = puzzle.CalculateHeuristic(start);
        int start_id = AddState(start, start_zero, start_h);
        dist[start_id] = 0;

        SearchQueue queue;
        queue.Push(start_id, static_cast<size_t>(start_h));

        while (!queue.Empty()) {
            QueueEntry entry = queue.Pop();
            int vertex = entry.vertex;

            if (static_cast<size_t>(dist[vertex] + heuristic[vertex]) != entry.priority) continue;

            uint64_t state = states.GetState(vertex);
            if (state == finish) return vertex;

            ExpandVertex(puzzle, queue, vertex, state);
        }

        return kInvalidStateId;
    }

    void ExpandVertex(const Puzzle &puzzle, SearchQueue &queue, int vertex, uint64_t state) {
        int zero_pos = zero[vertex];
        Direction opposite = Puzzle::Opposite(move[vertex]);

        for (size_t k = 0; k < kDirectionCount; k++) {
            Direction direction = static_cast<Direction>(k);
            if (direction == opposite) continue;

            int new_zero = puzzle.NextPosition(zero_pos, direction);
            if (new_zero == kInvalidPosition) continue;

            int value = Puzzle::Tile(state, new_zero);
            uint64_t next = state;
            next &= ~(kTileMask << (new_zero * kTileBits));
            next |= static_cast<uint64_t>(value) << (zero_pos * kTileBits);

            int new_h = heuristic[vertex] - puzzle.Distance(value, new_zero) +
                        puzzle.Distance(value, zero_pos);

            int neighbor = AddState(next, new_zero, new_h);
            RelaxNeighbor(queue, vertex, neighbor, direction);
        }
    }

    void RelaxNeighbor(SearchQueue &queue, int vertex, int neighbor, Direction direction) {
        int new_dist = dist[vertex] + kMoveCost;
        if (new_dist >= dist[neighbor]) return;

        dist[neighbor] = static_cast<unsigned short>(new_dist);
        parent[neighbor] = vertex;
        move[neighbor] = direction;

        size_t new_f = static_cast<size_t>(new_dist + heuristic[neighbor]);
        queue.Push(neighbor, new_f);
    }

    static char DirectionChar(Direction direction) {
        switch (direction) {
            case Direction::Down: return 'D';
            case Direction::Up: return 'U';
            case Direction::Right: return 'R';
            case Direction::Left: return 'L';
            case Direction::None: return '\0';
        }
        return '\0';
    }

    std::vector<char> RestorePath(int finish_id) const {
        std::vector<char> answer;
        while (parent[finish_id] != kInvalidStateId) {
            answer.push_back(DirectionChar(move[finish_id]));
            finish_id = parent[finish_id];
        }
        std::reverse(answer.begin(), answer.end());
        return answer;
    }

    int AddState(uint64_t state, int zero_pos, int h) {
        int id = states.AddState(state);
        if (static_cast<size_t>(id) == parent.size()) {
            parent.push_back(kInvalidStateId);
            dist.push_back(USHRT_MAX);
            heuristic.push_back(static_cast<unsigned char>(h));
            zero.push_back(static_cast<unsigned char>(zero_pos));
            move.push_back(Direction::None);
        }
        return id;
    }

    StateTable states;
    std::vector<int> parent;
    std::vector<unsigned short> dist;
    std::vector<unsigned char> heuristic;
    std::vector<unsigned char> zero;
    std::vector<Direction> move;
};

int main() {
    Board start_array{};
    int start_zero = 0;
    for (int pos = 0; pos < kCellCount; pos++) {
        std::cin >> start_array[pos];
        if (start_array[pos] == kEmptyTile) start_zero = pos;
    }

    if (!Puzzle::IsPuzzleSolvable(start_array)) {
        std::cout << "-1\n";
        return 0;
    }

    Puzzle puzzle;
    SearchResult result = AStar::Solve(puzzle, Puzzle::Encode(start_array), start_zero);

    if (!result.found) {
        std::cout << "-1\n";
        return 0;
    }

    std::cout << result.path.size() << '\n';
    for (char move : result.path) std::cout << move;
    std::cout << '\n';
}
