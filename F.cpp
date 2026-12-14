#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <string>
#include <climits>


struct edge {
    int to;
    int cap;
    int flow;
};


class graph {
    public:

    graph(int n) :
        ver(n),
        edge_list(n, std::vector<int>()),
        edges(),
        dist(n, -1),
        ptr(n, 0) {}

    void add_edge(int ver1, int ver2, int cap) {
        edge_list[ver1].push_back(edges.size());
        edges.push_back({ver2, cap, 0});

        edge_list[ver2].push_back(edges.size());
        edges.push_back({ver1, 0, 0});
    }


    int ver;
    std::vector<std::vector<int>> edge_list;
    std::vector<edge> edges;
    std::vector<int> dist;
    std::vector<int> ptr;
};


bool bfs(graph &g, int start, int finish) {
    std::fill(g.dist.begin(), g.dist.end(), -1);

    std::queue<int> queue;

    g.dist[start] = 0;
    queue.push(start);

    while (!queue.empty()) {
        int v = queue.front();
        queue.pop();

        for (auto id : g.edge_list[v]) {
            int to = g.edges[id].to;

            if (g.edges[id].cap > g.edges[id].flow && g.dist[to] == -1) {
                g.dist[to] = g.dist[v] + 1;
                queue.push(to);
            }
        }
    }

    return g.dist[finish] != -1;
}


int dfs_flow(graph &g, int start, int finish, int flow) {
    if (start == finish || flow == 0) return flow;

    for (int &i = g.ptr[start]; i < (int)g.edge_list[start].size(); i++) {
        int id = g.edge_list[start][i];
        int to = g.edges[id].to;

        if (g.dist[to] != g.dist[start] + 1) continue;

        int cap = g.edges[id].cap - g.edges[id].flow;
        int pushed = dfs_flow(g, to, finish, std::min(flow, cap));

        if (pushed == 0) continue;

        g.edges[id].flow += pushed;
        g.edges[id ^ 1].flow -= pushed;

        return pushed;
    }

    return 0;
}


int dinic(graph &g, int start, int finish) {
    int answer = 0;

    while (bfs(g, start, finish)) {
        std::fill(g.ptr.begin(), g.ptr.end(), 0);

        while (true) {
            int flow = dfs_flow(g, start, finish, INT_MAX);

            if (flow == 0) break;

            answer += flow;
        }
    }

    return answer;
}


int main() {
    int n = 0;
    int m = 0;

    std::cin >> n >> m;

    std::vector<std::string> field(n);

    for (auto &row : field) {
        std::cin >> row;
    }

    int start = n + m;
    int finish = n + m + 1;

    graph graph1(n + m + 2);

    for (int i = 0; i < n; i++) {
        int count = 0;
        int crosses = 0;

        for (int j = 0; j < m; j++) {
            if (field[i][j] != 'X') count++;
            if (field[i][j] == '+') crosses++;

            if (field[i][j] == '?') {
                graph1.add_edge(i, n + j, 1);
            }
        }

        graph1.add_edge(start, i, count / 2 - crosses);
    }

    for (int j = 0; j < m; j++) {
        int count = 0;
        int crosses = 0;

        for (int i = 0; i < n; i++) {
            if (field[i][j] != 'X') count++;
            if (field[i][j] == '+') crosses++;
        }

        graph1.add_edge(n + j, finish, count / 2 - crosses);
    }

    dinic(graph1, start, finish);

    for (int i = 0; i < n; i++) {
        for (auto id : graph1.edge_list[i]) {
            int to = graph1.edges[id].to;

            if (to < n || to >= n + m) continue;

            if (graph1.edges[id].flow == 1) {
                field[i][to - n] = '+';
            } else {
                field[i][to - n] = '-';
            }
        }

        std::cout << field[i] << "\n";
    }
}
