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
            next_zero[pos].fill(-1);
            int row = pos / kWidth;
            int col = pos % kWidth;
            if (row > 0) next_zero[pos][index(Direction::Down)] = pos - kWidth;
            if (row < kWidth - 1) next_zero[pos][index(Direction::Up)] = pos + kWidth;
            if (col > 0) next_zero[pos][index(Direction::Right)] = pos - 1;
            if (col < kWidth - 1) next_zero[pos][index(Direction::Left)] = pos + 1;
        }
    }

    static size_t index(Direction direction) {
        return static_cast<size_t>(direction);
    }

    static int tile(uint64_t state, int pos) {
        return static_cast<int>((state >> (pos * kTileBits)) & kTileMask);
    }

    static uint64_t encode(const Board &board) {
        uint64_t state = 0;
        for (int pos = 0; pos < kCellCount; pos++) {
            state |= static_cast<uint64_t>(board[pos]) << (pos * kTileBits);
        }
        return state;
    }

    static uint64_t finish_state() {
        Board board{};
        for (int pos = 0; pos < kCellCount - 1; pos++) board[pos] = pos + 1;
        return encode(board);
    }

    static bool is_puzzle_solvable(const Board &board) {
        int inversions = 0;
        int zero = 0;
        for (int i = 0; i < kCellCount; i++) {
            if (board[i] == 0) zero = i;
            for (int j = i + 1; j < kCellCount; j++) {
                if (board[i] && board[j] && board[i] > board[j]) inversions++;
            }
        }
        return (inversions + kWidth - zero / kWidth) % 2 == 1;
    }

    int calculate_heuristic(uint64_t state) const {
        int result = 0;
        for (int pos = 0; pos < kCellCount; pos++) {
            int value = tile(state, pos);
            if (value != 0) result += manhattan[value][pos];
        }
        return result;
    }

    int next_position(int zero, Direction direction) const {
        return next_zero[zero][index(direction)];
    }

    int distance(int value, int pos) const {
        return manhattan[value][pos];
    }

private:
    std::array<std::array<unsigned char, kCellCount>, kCellCount> manhattan{};
    std::array<std::array<int, kDirectionCount>, kCellCount> next_zero{};
};

class StateTable {
public:
    static constexpr size_t kStateReserve = size_t{1} << 19;

    StateTable() : hash_table(kInitialTableSize, -1) {
        states.reserve(kStateReserve);
    }

    int add_state(uint64_t state) {
        if ((states.size() + 1) * kLoadDenominator > hash_table.size() * kLoadNumerator) {
            rehash();
        }
        size_t mask = hash_table.size() - 1;
        size_t pos = hash_value(state) & mask;
        while (hash_table[pos] != -1) {
            int id = hash_table[pos];
            if (states[id] == state) return id;
            pos = (pos + 1) & mask;
        }
        int id = static_cast<int>(states.size());
        hash_table[pos] = id;
        states.push_back(state);
        return id;
    }

    uint64_t get_state(int id) const { return states[id]; }

private:
    static constexpr size_t kInitialTableSize = size_t{1} << 20;
    static constexpr size_t kLoadDenominator = 10;
    static constexpr size_t kLoadNumerator = 7;
    static constexpr int kFirstShift = 30;
    static constexpr int kSecondShift = 27;
    static constexpr int kThirdShift = 31;
    static constexpr uint64_t kFirstMultiplier = 0xbf58476d1ce4e5b9ULL;
    static constexpr uint64_t kSecondMultiplier = 0x94d049bb133111ebULL;

    static uint64_t hash_value(uint64_t value) {
        value ^= value >> kFirstShift;
        value *= kFirstMultiplier;
        value ^= value >> kSecondShift;
        value *= kSecondMultiplier;
        value ^= value >> kThirdShift;
        return value;
    }

    void rehash() {
        std::vector<int> new_table(hash_table.size() * 2, -1);
        size_t mask = new_table.size() - 1;
        for (size_t id = 0; id < states.size(); id++) {
            size_t pos = hash_value(states[id]) & mask;
            while (new_table[pos] != -1) pos = (pos + 1) & mask;
            new_table[pos] = static_cast<int>(id);
        }
        hash_table.swap(new_table);
    }

    std::vector<uint64_t> states;
    std::vector<int> hash_table;
};

class AStar {
public:
    explicit AStar(const Puzzle &puzzle) : puzzle(puzzle) {
        parent.reserve(StateTable::kStateReserve);
        dist.reserve(StateTable::kStateReserve);
        heuristic.reserve(StateTable::kStateReserve);
        zero.reserve(StateTable::kStateReserve);
        move.reserve(StateTable::kStateReserve);
    }

    int search(uint64_t start, uint64_t finish, int start_zero) {
        int start_h = puzzle.calculate_heuristic(start);
        int start_id = add_state(start, start_zero, start_h);
        dist[start_id] = 0;
        std::vector<std::vector<int>> queue(kInitialQueueSize);
        queue[start_h].push_back(start_id);
        size_t queue_size = 1;
        size_t current_f = static_cast<size_t>(start_h);
        while (queue_size) {
            while (current_f < queue.size() && queue[current_f].empty()) current_f++;
            int vertex = queue[current_f].back();
            queue[current_f].pop_back();
            queue_size--;
            if (static_cast<size_t>(dist[vertex] + heuristic[vertex]) != current_f) continue;
            uint64_t state = states.get_state(vertex);
            if (state == finish) return vertex;
            int zero_pos = zero[vertex];
            for (size_t k = 0; k < kDirectionCount; k++) {
                Direction direction = static_cast<Direction>(k);
                if (move[vertex] != Direction::None && k == (Puzzle::index(move[vertex]) ^ 1)) continue;
                int new_zero = puzzle.next_position(zero_pos, direction);
                if (new_zero == -1) continue;
                int value = Puzzle::tile(state, new_zero);
                uint64_t next = state;
                next &= ~(kTileMask << (new_zero * kTileBits));
                next |= static_cast<uint64_t>(value) << (zero_pos * kTileBits);
                int new_h = heuristic[vertex];
                new_h -= puzzle.distance(value, new_zero);
                new_h += puzzle.distance(value, zero_pos);
                int neighbor = add_state(next, new_zero, new_h);
                int new_dist = dist[vertex] + 1;
                if (new_dist >= dist[neighbor]) continue;
                dist[neighbor] = static_cast<unsigned short>(new_dist);
                parent[neighbor] = vertex;
                move[neighbor] = direction;
                size_t new_f = static_cast<size_t>(new_dist + new_h);
                if (new_f >= queue.size()) queue.resize(new_f + kQueueGrowth);
                queue[new_f].push_back(neighbor);
                queue_size++;
            }
        }
        return -1;
    }

    std::vector<char> restore_path(int finish_id) const {
        constexpr std::array<char, kDirectionCount> move_char = {'D', 'U', 'R', 'L'};
        std::vector<char> answer;
        while (parent[finish_id] != -1) {
            answer.push_back(move_char[Puzzle::index(move[finish_id])]);
            finish_id = parent[finish_id];
        }
        std::reverse(answer.begin(), answer.end());
        return answer;
    }

private:
    static constexpr size_t kInitialQueueSize = 128;
    static constexpr size_t kQueueGrowth = 32;

    int add_state(uint64_t state, int zero_pos, int h) {
        int id = states.add_state(state);
        if (static_cast<size_t>(id) == parent.size()) {
            parent.push_back(-1);
            dist.push_back(USHRT_MAX);
            heuristic.push_back(static_cast<unsigned char>(h));
            zero.push_back(static_cast<unsigned char>(zero_pos));
            move.push_back(Direction::None);
        }
        return id;
    }

    const Puzzle &puzzle;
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
        if (start_array[pos] == 0) start_zero = pos;
    }
    if (!Puzzle::is_puzzle_solvable(start_array)) {
        std::cout << "-1\n";
        return 0;
    }
    Puzzle puzzle;
    AStar solver(puzzle);
    int finish_id = solver.search(Puzzle::encode(start_array), Puzzle::finish_state(), start_zero);
    std::vector<char> answer = solver.restore_path(finish_id);
    std::cout << answer.size() << '\n';
    for (char move : answer) std::cout << move;
    std::cout << '\n';
}
