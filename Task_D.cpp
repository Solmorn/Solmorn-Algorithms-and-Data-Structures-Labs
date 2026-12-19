#include <algorithm>
#include <climits>
#include <fstream>
#include <utility>
#include <vector>


struct Edge {
    size_t from;
    size_t to;
    int weight;
};


class Graph {
public:
    explicit Graph(size_t vertex_count) : edge_list(vertex_count) {}

    void add_edge(size_t from, size_t to, int weight) {
        edge_list[from].push_back({to, weight});
        edge_list[to].push_back({from, weight});
    }

    size_t vertex_count() const {
        return edge_list.size();
    }

    const std::vector<std::pair<size_t, int>> &neighbors(size_t vertex) const {
        return edge_list[vertex];
    }

private:
    std::vector<std::vector<std::pair<size_t, int>>> edge_list;
};


class Dsu {
public:
    explicit Dsu(size_t vertex_count) : parent(vertex_count), rank(vertex_count, 0) {
        for (size_t vertex = 0; vertex < vertex_count; vertex++) {
            parent[vertex] = vertex;
        }
    }

    bool merge(size_t from, size_t to) {
        from = find(from);
        to = find(to);

        if (from == to) return false;

        if (rank[from] < rank[to]) {
            std::swap(from, to);
        }

        parent[to] = from;

        if (rank[from] == rank[to]) {
            rank[from]++;
        }

        return true;
    }

private:
    size_t find(size_t vertex) {
        if (parent[vertex] == vertex) return vertex;

        parent[vertex] = find(parent[vertex]);

        return parent[vertex];
    }

    std::vector<size_t> parent;
    std::vector<size_t> rank;
};


template <typename Visitor>
void dfs(const Graph &graph, size_t vertex, size_t parent, Visitor &visitor) {
    for (const auto &edge : graph.neighbors(vertex)) {
        size_t to = edge.first;
        int weight = edge.second;

        if (to == parent) continue;

        visitor.tree_edge(vertex, to, weight);
        dfs(graph, to, vertex, visitor);
    }
}


class TreeVisitor {
public:
    explicit TreeVisitor(size_t vertex_count) : parent(vertex_count), depth(vertex_count, 0), parent_weight(vertex_count, 0) {}

    void tree_edge(size_t from, size_t to, int weight) {
        parent[to] = from;
        depth[to] = depth[from] + 1;
        parent_weight[to] = weight;
    }

    size_t get_parent(size_t vertex) const {
        return parent[vertex];
    }

    size_t get_depth(size_t vertex) const {
        return depth[vertex];
    }

    int get_parent_weight(size_t vertex) const {
        return parent_weight[vertex];
    }

private:
    std::vector<size_t> parent;
    std::vector<size_t> depth;
    std::vector<int> parent_weight;
};


class Lca {
public:
    Lca(const Graph &tree, size_t root) : visitor(tree.vertex_count()) {
        dfs(tree, root, root, visitor);
    }

    int min_edge(size_t from, size_t to) const {
        if (from == to) return 0;

        size_t ancestor = find_ancestor(from, to);
        int answer = INT_MAX;

        while (from != ancestor) {
            answer = std::min(answer, visitor.get_parent_weight(from));
            from = visitor.get_parent(from);
        }

        while (to != ancestor) {
            answer = std::min(answer, visitor.get_parent_weight(to));
            to = visitor.get_parent(to);
        }

        return answer;
    }

private:
    size_t find_ancestor(size_t from, size_t to) const {
        while (visitor.get_depth(from) > visitor.get_depth(to)) {
            from = visitor.get_parent(from);
        }

        while (visitor.get_depth(to) > visitor.get_depth(from)) {
            to = visitor.get_parent(to);
        }

        while (from != to) {
            from = visitor.get_parent(from);
            to = visitor.get_parent(to);
        }

        return from;
    }

    TreeVisitor visitor;
};


Graph build_maximum_spanning_tree(size_t vertex_count, std::vector<Edge> edges) {
    std::sort(edges.begin(), edges.end(), [](const Edge &first, const Edge &second) {
        return first.weight > second.weight;
    });

    Graph tree(vertex_count);
    Dsu sets(vertex_count);
    size_t edge_count = 0;

    for (const auto &edge : edges) {
        if (sets.merge(edge.from, edge.to)) {
            tree.add_edge(edge.from, edge.to, edge.weight);
            edge_count++;

            if (edge_count == vertex_count - 1) break;
        }
    }

    return tree;
}


int main() {
    std::ifstream in("input.txt");
    std::ofstream out("output.txt");

    size_t n = 0;
    size_t m = 0;
    size_t k = 0;

    in >> n >> m >> k;

    std::vector<Edge> edges;

    for (size_t i = 0; i < m; i++) {
        size_t from = 0;
        size_t to = 0;
        int weight = 0;

        in >> from >> to >> weight;
        edges.push_back({from - 1, to - 1, weight});
    }

    Graph tree = build_maximum_spanning_tree(n, edges);
    Lca lca(tree, 0);

    while (k--) {
        size_t from = 0;
        size_t to = 0;

        in >> from >> to;
        out << lca.min_edge(from - 1, to - 1) << "\n";
    }
}
