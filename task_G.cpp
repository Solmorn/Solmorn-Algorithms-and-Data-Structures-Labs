#include <cstdio>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <climits>


unsigned char manhattan[16][16];
int next_zero[16][4];

char move_char[4] = {'D', 'U', 'R', 'L'};


class graph {
    public:

    graph() : ver(0), hash_table(1 << 20, -1) {
        vertex_state.reserve(1 << 19);
        parent.reserve(1 << 19);
        dist.reserve(1 << 19);
        heuristic.reserve(1 << 19);
        zero.reserve(1 << 19);
        move.reserve(1 << 19);
    }

    uint64_t hash_value(uint64_t value) {
        value ^= value >> 30;
        value *= 0xbf58476d1ce4e5b9ULL;
        value ^= value >> 27;
        value *= 0x94d049bb133111ebULL;
        value ^= value >> 31;

        return value;
    }

    void rehash() {
        std::vector<int> new_table(hash_table.size() * 2, -1);
        int mask = new_table.size() - 1;

        for (int i = 0; i < ver; i++) {
            int pos = hash_value(vertex_state[i]) & mask;

            while (new_table[pos] != -1) {
                pos = (pos + 1) & mask;
            }

            new_table[pos] = i;
        }

        hash_table.swap(new_table);
    }

    int add_state(uint64_t state, int zero_pos, int h) {
        if ((ver + 1) * 10 > (int)hash_table.size() * 7) {
            rehash();
        }

        int mask = hash_table.size() - 1;
        int pos = hash_value(state) & mask;

        while (hash_table[pos] != -1) {
            int id = hash_table[pos];

            if (vertex_state[id] == state) {
                return id;
            }

            pos = (pos + 1) & mask;
        }

        int id = ver++;

        hash_table[pos] = id;

        vertex_state.push_back(state);
        parent.push_back(-1);
        dist.push_back(USHRT_MAX);
        heuristic.push_back(h);
        zero.push_back(zero_pos);
        move.push_back(4);

        return id;
    }


    int ver;

    std::vector<uint64_t> vertex_state;
    std::vector<int> parent;
    std::vector<unsigned short> dist;
    std::vector<unsigned char> heuristic;
    std::vector<unsigned char> zero;
    std::vector<unsigned char> move;

    std::vector<int> hash_table;
};


int h(uint64_t state) {
    int result = 0;

    for (int i = 0; i < 16; i++) {
        int value = (state >> (i * 4)) & 15;

        if (value != 0) {
            result += manhattan[value][i];
        }
    }

    return result;
}


bool solvable(int state[16]) {
    int inversions = 0;
    int zero = 0;

    for (int i = 0; i < 16; i++) {
        if (state[i] == 0) zero = i;

        for (int j = i + 1; j < 16; j++) {
            if (state[i] && state[j] && state[i] > state[j]) {
                inversions++;
            }
        }
    }

    return (inversions + 4 - zero / 4) % 2 == 1;
}


int a_star(graph &g, uint64_t start, uint64_t finish, int start_zero) {
    int start_h = h(start);
    int start_id = g.add_state(start, start_zero, start_h);

    g.dist[start_id] = 0;

    std::vector<std::vector<int>> queue(128);

    queue[start_h].push_back(start_id);

    int queue_size = 1;
    int current_f = start_h;

    while (queue_size) {
        while (current_f < (int)queue.size() && queue[current_f].empty()) {
            current_f++;
        }

        int v = queue[current_f].back();

        queue[current_f].pop_back();
        queue_size--;

        if (g.dist[v] + g.heuristic[v] != current_f) continue;

        uint64_t state = g.vertex_state[v];

        if (state == finish) return v;

        int zero = g.zero[v];

        for (int k = 0; k < 4; k++) {
            if (g.move[v] != 4 && k == (g.move[v] ^ 1)) continue;

            int new_zero = next_zero[zero][k];

            if (new_zero == -1) continue;

            int value = (state >> (new_zero * 4)) & 15;

            uint64_t next = state;

            next &= ~(15ULL << (new_zero * 4));
            next |= (uint64_t)value << (zero * 4);

            int new_h = g.heuristic[v];
            new_h -= manhattan[value][new_zero];
            new_h += manhattan[value][zero];

            int u = g.add_state(next, new_zero, new_h);
            int new_dist = g.dist[v] + 1;

            if (new_dist >= g.dist[u]) continue;

            g.dist[u] = new_dist;
            g.parent[u] = v;
            g.move[u] = k;

            int new_f = new_dist + new_h;

            if (new_f >= (int)queue.size()) {
                queue.resize(new_f + 32);
            }

            queue[new_f].push_back(u);
            queue_size++;
        }
    }

    return -1;
}


int main() {
    int start_array[16];
    int start_zero = 0;

    for (int i = 0; i < 16; i++) {
        std::scanf("%d", &start_array[i]);

        if (start_array[i] == 0) {
            start_zero = i;
        }
    }

    if (!solvable(start_array)) {
        std::printf("-1\n");

        return 0;
    }

    for (int value = 1; value < 16; value++) {
        int finish = value - 1;

        for (int pos = 0; pos < 16; pos++) {
            manhattan[value][pos] =
                std::abs(pos / 4 - finish / 4) +
                std::abs(pos % 4 - finish % 4);
        }
    }

    for (int i = 0; i < 16; i++) {
        for (int j = 0; j < 4; j++) {
            next_zero[i][j] = -1;
        }

        int row = i / 4;
        int col = i % 4;

        if (row > 0) next_zero[i][0] = i - 4;
        if (row < 3) next_zero[i][1] = i + 4;
        if (col > 0) next_zero[i][2] = i - 1;
        if (col < 3) next_zero[i][3] = i + 1;
    }

    uint64_t start = 0;
    uint64_t finish = 0;

    for (int i = 0; i < 16; i++) {
        start |= (uint64_t)start_array[i] << (i * 4);
    }

    for (int i = 0; i < 15; i++) {
        finish |= (uint64_t)(i + 1) << (i * 4);
    }

    graph graph1;

    int finish_id = a_star(graph1, start, finish, start_zero);

    std::vector<char> answer;

    while (graph1.parent[finish_id] != -1) {
        answer.push_back(move_char[graph1.move[finish_id]]);
        finish_id = graph1.parent[finish_id];
    }

    std::reverse(answer.begin(), answer.end());

    std::printf("%d\n", (int)answer.size());

    for (auto move : answer) {
        std::printf("%c", move);
    }

    std::printf("\n");
}
