#include <algorithm>
#include <climits>
#include <cstddef>
#include <fstream>
#include <stack>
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

    void AddEdge(size_t from, size_t to, int weight) {
        edge_list[from].push_back({to, weight});
        edge_list[to].push_back({from, weight});
    }

    size_t VertexCount() const {
        return edge_list.size();
    }

    const std::vector<std::pair<size_t, int>> &Neighbors(size_t vertex) const {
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

    bool Merge(size_t from, size_t to) {
        from = Find(from);
        to = Find(to);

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
    size_t Find(size_t vertex) {
        if (parent[vertex] == vertex) return vertex;

        parent[vertex] = Find(parent[vertex]);

        return parent[vertex];
    }

    std::vector<size_t> parent;
    std::vector<size_t> rank;
};


struct DfsFrame {
    size_t vertex;
    size_t parent;
    size_t next_edge;
};


template <typename Visitor>
void dfs(const Graph &graph, size_t root, Visitor &visitor) {
    std::stack<DfsFrame> stack;
    stack.push({root, root, 0});

    while (!stack.empty()) {
        DfsFrame &frame = stack.top();
        const auto &neighbors = graph.Neighbors(frame.vertex);

        if (frame.next_edge == neighbors.size()) {
            stack.pop();
            continue;
        }

        const auto &edge = neighbors[frame.next_edge++];
        size_t to = edge.first;

        if (to == frame.parent) continue;

        visitor.TreeEdge(frame.vertex, to, edge.second);
        stack.push({to, frame.vertex, 0});
    }
}


class TreeVisitor {
public:
    TreeVisitor(size_t vertex_count, size_t root) : parent(vertex_count), depth(vertex_count, 0), parent_weight(vertex_count, 0) {
        parent[root] = root;
    }

    void TreeEdge(size_t from, size_t to, int weight) {
        parent[to] = from;
        depth[to] = depth[from] + 1;
        parent_weight[to] = weight;
    }

    size_t GetParent(size_t vertex) const {
        return parent[vertex];
    }

    size_t GetDepth(size_t vertex) const {
        return depth[vertex];
    }

    int GetParentWeight(size_t vertex) const {
        return parent_weight[vertex];
    }

private:
    std::vector<size_t> parent;
    std::vector<size_t> depth;
    std::vector<int> parent_weight;
};


class Lca {
public:
    Lca(const Graph &tree, size_t root) : visitor(tree.VertexCount(), root) {
        dfs(tree, root, visitor);
    }

    int MinEdge(size_t from, size_t to) const {
        if (from == to) return 0;

        size_t ancestor = FindAncestor(from, to);
        int answer = INT_MAX;

        while (from != ancestor) {
            answer = std::min(answer, visitor.GetParentWeight(from));
            from = visitor.GetParent(from);
        }

        while (to != ancestor) {
            answer = std::min(answer, visitor.GetParentWeight(to));
            to = visitor.GetParent(to);
        }

        return answer;
    }

private:
    size_t FindAncestor(size_t from, size_t to) const {
        while (visitor.GetDepth(from) > visitor.GetDepth(to)) {
            from = visitor.GetParent(from);
        }

        while (visitor.GetDepth(to) > visitor.GetDepth(from)) {
            to = visitor.GetParent(to);
        }

        while (from != to) {
            from = visitor.GetParent(from);
            to = visitor.GetParent(to);
        }

        return from;
    }

    TreeVisitor visitor;
};


Graph build_maximum_spanning_tree(size_t vertex_count, std::vector<Edge> &edges) {
    std::sort(edges.begin(), edges.end(), [](const Edge &first, const Edge &second) {
        return first.weight > second.weight;
    });

    Graph tree(vertex_count);
    Dsu sets(vertex_count);
    size_t edge_count = 0;

    for (const auto &edge : edges) {
        if (sets.Merge(edge.from, edge.to)) {
            tree.AddEdge(edge.from, edge.to, edge.weight);
            edge_count++;

            if (edge_count == vertex_count - 1) break;
        }
    }

    return tree;
}


std::vector<Edge> read_edges(std::istream &in, size_t edge_count) {
    std::vector<Edge> edges;
    edges.reserve(edge_count);

    for (size_t i = 0; i < edge_count; i++) {
        size_t from = 0;
        size_t to = 0;
        int weight = 0;

        in >> from >> to >> weight;
        edges.push_back({from - 1, to - 1, weight});
    }

    return edges;
}


int main() {
    std::ifstream in("input.txt");
    std::ofstream out("output.txt");

    size_t vertex_count = 0;
    size_t edge_count = 0;
    size_t query_count = 0;

    in >> vertex_count >> edge_count >> query_count;
    std::vector<Edge> edges = read_edges(in, edge_count);

    Graph tree = build_maximum_spanning_tree(vertex_count, edges);
    Lca lca(tree, 0);

    for (size_t i = 0; i < query_count; i++) {
        size_t from = 0;
        size_t to = 0;

        in >> from >> to;
        out << lca.MinEdge(from - 1, to - 1) << "\n";
    }
}
