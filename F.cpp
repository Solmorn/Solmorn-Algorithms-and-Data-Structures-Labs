#include <algorithm>
#include <climits>
#include <cstddef>
#include <iostream>
#include <queue>
#include <string>
#include <vector>


struct Edge {
    size_t to;
    int capacity;
};


class Graph {
public:
    explicit Graph(size_t vertex_count) : edge_list(vertex_count) {}

    void add_edge(size_t from, size_t to, int capacity) {
        edge_list[from].push_back(edges.size());
        edges.push_back({to, capacity});
        edge_list[to].push_back(edges.size());
        edges.push_back({from, 0});
    }

    size_t vertex_count() const {
        return edge_list.size();
    }

    size_t edge_count() const {
        return edges.size();
    }

    const std::vector<size_t> &get_edges(size_t vertex) const {
        return edge_list[vertex];
    }

    const Edge &get_edge(size_t id) const {
        return edges[id];
    }

private:
    std::vector<std::vector<size_t>> edge_list;
    std::vector<Edge> edges;
};


class Dinic {
public:
    explicit Dinic(const Graph &graph) : graph(graph), flow(graph.edge_count(), 0),
        dist(graph.vertex_count(), -1), ptr(graph.vertex_count(), 0) {}

    int max_flow(size_t start, size_t finish) {
        std::fill(flow.begin(), flow.end(), 0);
        int answer = 0;

        while (bfs(start, finish)) {
            std::fill(ptr.begin(), ptr.end(), 0);

            while (true) {
                int pushed = dfs_flow(start, finish, INT_MAX);
                if (pushed == 0) break;
                answer += pushed;
            }
        }

        return answer;
    }

    int get_flow(size_t id) const {
        return flow[id];
    }

private:
    bool bfs(size_t start, size_t finish) {
        std::fill(dist.begin(), dist.end(), -1);
        std::queue<size_t> queue;
        dist[start] = 0;
        queue.push(start);

        while (!queue.empty()) {
            size_t vertex = queue.front();
            queue.pop();

            for (size_t id : graph.get_edges(vertex)) {
                const Edge &edge = graph.get_edge(id);
                size_t to = edge.to;

                if (edge.capacity > flow[id] && dist[to] == -1) {
                    dist[to] = dist[vertex] + 1;
                    queue.push(to);
                }
            }
        }

        return dist[finish] != -1;
    }

    int dfs_flow(size_t start, size_t finish, int available_flow) {
        if (start == finish || available_flow == 0) return available_flow;

        const auto &edges = graph.get_edges(start);

        for (size_t &i = ptr[start]; i < edges.size(); i++) {
            size_t id = edges[i];
            const Edge &edge = graph.get_edge(id);
            size_t to = edge.to;

            if (dist[to] != dist[start] + 1) continue;

            int capacity = edge.capacity - flow[id];
            int pushed = dfs_flow(to, finish, std::min(available_flow, capacity));

            if (pushed == 0) continue;

            flow[id] += pushed;
            flow[id ^ 1] -= pushed;

            return pushed;
        }

        return 0;
    }

    const Graph &graph;
    std::vector<int> flow;
    std::vector<int> dist;
    std::vector<size_t> ptr;
};


Graph build_network(const std::vector<std::string> &field, size_t n, size_t m) {
    size_t start = n + m;
    size_t finish = n + m + 1;
    Graph graph(n + m + 2);

    for (size_t i = 0; i < n; i++) {
        int count = 0;
        int crosses = 0;

        for (size_t j = 0; j < m; j++) {
            if (field[i][j] != 'X') count++;
            if (field[i][j] == '+') crosses++;

            if (field[i][j] == '?') {
                graph.add_edge(i, n + j, 1);
            }
        }

        graph.add_edge(start, i, count / 2 - crosses);
    }

    for (size_t j = 0; j < m; j++) {
        int count = 0;
        int crosses = 0;

        for (size_t i = 0; i < n; i++) {
            if (field[i][j] != 'X') count++;
            if (field[i][j] == '+') crosses++;
        }

        graph.add_edge(n + j, finish, count / 2 - crosses);
    }

    return graph;
}


void fill_field(std::vector<std::string> &field, size_t n, size_t m) {
    Graph graph = build_network(field, n, m);
    Dinic dinic(graph);
    dinic.max_flow(n + m, n + m + 1);

    for (size_t i = 0; i < n; i++) {
        for (size_t id : graph.get_edges(i)) {
            size_t to = graph.get_edge(id).to;

            if (to < n || to >= n + m) continue;

            if (dinic.get_flow(id) == 1) {
                field[i][to - n] = '+';
            } else {
                field[i][to - n] = '-';
            }
        }
    }
}


int main() {
    size_t n = 0;
    size_t m = 0;

    std::cin >> n >> m;

    std::vector<std::string> field(n);

    for (auto &row : field) {
        std::cin >> row;
    }

    fill_field(field, n, m);

    for (const auto &row : field) {
        std::cout << row << "\n";
    }
}
