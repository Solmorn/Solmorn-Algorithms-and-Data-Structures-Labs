#include <algorithm>
#include <cstddef>
#include <fstream>
#include <stack>
#include <utility>
#include <vector>


class Graph {
public:
    explicit Graph(size_t vertex_count) : edge_list(vertex_count) {}

    void AddEdge(size_t from, size_t to) {
        size_t edge_index = input_edge_list.size();
        input_edge_list.emplace_back(from, to);
        edge_list[from].emplace_back(to, edge_index);
        edge_list[to].emplace_back(from, edge_index);
    }

    size_t VertexCount() const { return edge_list.size(); }

    const std::vector<std::pair<size_t, size_t>> &Neighbors(size_t vertex) const {
        return edge_list[vertex];
    }

    const std::vector<std::pair<size_t, size_t>> &Edges() const {
        return input_edge_list;
    }

private:
    std::vector<std::vector<std::pair<size_t, size_t>>> edge_list;
    std::vector<std::pair<size_t, size_t>> input_edge_list;
};


class DfsVisitor {
public:
    void DiscoverVertex(size_t) {}
    void TreeEdge(size_t, size_t) {}
    void BackEdge(size_t, size_t) {}
    void FinishEdge(size_t, size_t, size_t) {}
    void FinishComponent() {}
};


struct DfsFrame {
    size_t vertex;
    size_t parent_edge;
    size_t next_edge;
};


template <class Visitor>
void dfs(const Graph &graph, size_t root, std::vector<bool> &used, Visitor &visitor, const std::vector<bool> &ignored_edges = {}) {
    std::stack<DfsFrame> stack;
    stack.push({root, graph.Edges().size(), 0});
    used[root] = true;
    visitor.DiscoverVertex(root);

    while (!stack.empty()) {
        DfsFrame &frame = stack.top();
        size_t vertex = frame.vertex;
        const auto &neighbors = graph.Neighbors(vertex);

        if (frame.next_edge == neighbors.size()) {
            size_t parent_edge = frame.parent_edge;
            stack.pop();

            if (!stack.empty()) {
                visitor.FinishEdge(stack.top().vertex, vertex, parent_edge);
            }

            continue;
        }

        const auto &[neighbor, edge_index] = neighbors[frame.next_edge++];
        if (edge_index == frame.parent_edge) continue;
        if (!ignored_edges.empty() && ignored_edges[edge_index]) continue;

        if (!used[neighbor]) {
            visitor.TreeEdge(vertex, neighbor);
            used[neighbor] = true;
            visitor.DiscoverVertex(neighbor);
            stack.push({neighbor, edge_index, 0});
        } else {
            visitor.BackEdge(vertex, neighbor);
        }
    }

    visitor.FinishComponent();
}


template <class Visitor>
void dfs_forest(const Graph &graph, Visitor &visitor, const std::vector<bool> &ignored_edges = {}) {
    std::vector<bool> used(graph.VertexCount(), false);

    for (size_t vertex = 0; vertex < graph.VertexCount(); vertex++) {
        if (!used[vertex]) {
            dfs(graph, vertex, used, visitor, ignored_edges);
        }
    }
}


class BridgeVisitor : public DfsVisitor {
public:
    explicit BridgeVisitor(size_t vertex_count) : tin(vertex_count), low(vertex_count) {}

    void DiscoverVertex(size_t vertex) {
        tin[vertex] = counter++;
        low[vertex] = tin[vertex];
    }

    void BackEdge(size_t from, size_t to) {
        low[from] = std::min(low[from], tin[to]);
    }

    void FinishEdge(size_t from, size_t to, size_t edge_index) {
        low[from] = std::min(low[from], low[to]);
        if (low[to] > tin[from]) bridges.push_back(edge_index);
    }

    std::vector<size_t> TakeBridges() {
        return std::move(bridges);
    }

private:
    size_t counter = 0;
    std::vector<size_t> tin;
    std::vector<size_t> low;
    std::vector<size_t> bridges;
};


std::vector<size_t> find_bridges(const Graph &graph) {
    BridgeVisitor visitor(graph.VertexCount());
    dfs_forest(graph, visitor);
    return visitor.TakeBridges();
}


struct Components {
    std::vector<size_t> labels;
    size_t count = 0;
};


class ComponentVisitor : public DfsVisitor {
public:
    explicit ComponentVisitor(size_t vertex_count) : components{std::vector<size_t>(vertex_count), 0} {}

    void DiscoverVertex(size_t vertex) {
        components.labels[vertex] = components.count;
    }

    void FinishComponent() {
        components.count++;
    }

    Components TakeResult() {
        return std::move(components);
    }

private:
    Components components;
};


Components find_components(const Graph &graph, const std::vector<size_t> &bridges) {
    std::vector<bool> is_bridge(graph.Edges().size(), false);
    for (size_t edge_index : bridges) is_bridge[edge_index] = true;

    ComponentVisitor visitor(graph.VertexCount());
    dfs_forest(graph, visitor, is_bridge);

    return visitor.TakeResult();
}


struct BridgeTree {
    Graph tree;
    std::vector<size_t> labels;
};


BridgeTree build_bridge_tree(const Graph &graph) {
    std::vector<size_t> bridges = find_bridges(graph);
    Components components = find_components(graph, bridges);

    Graph tree(components.count);

    for (size_t edge_index : bridges) {
        const auto &[from, to] = graph.Edges()[edge_index];
        tree.AddEdge(components.labels[from], components.labels[to]);
    }

    return {std::move(tree), std::move(components.labels)};
}


class TreeVisitor : public DfsVisitor {
public:
    explicit TreeVisitor(size_t vertex_count) : parent(vertex_count), depth(vertex_count, 0) {
        for (size_t vertex = 0; vertex < vertex_count; vertex++) parent[vertex] = vertex;
    }

    void TreeEdge(size_t from, size_t to) {
        parent[to] = from;
        depth[to] = depth[from] + 1;
    }

    const std::vector<size_t> &GetParent() const { return parent; }
    const std::vector<size_t> &GetDepth() const { return depth; }

private:
    std::vector<size_t> parent;
    std::vector<size_t> depth;
};


class Lca {
public:
    Lca(const Graph &graph, size_t root) {
        TreeVisitor visitor(graph.VertexCount());
        std::vector<bool> used(graph.VertexCount(), false);

        dfs(graph, root, used, visitor);

        depth = visitor.GetDepth();
        BuildTable(visitor.GetParent());
    }

    size_t Find(size_t from, size_t to) const {
        if (depth[from] < depth[to]) std::swap(from, to);
        size_t diff = depth[from] - depth[to];

        for (size_t i = up.size(); i > 0; i--) {
            size_t step = size_t{1} << (i - 1);
            if (diff >= step) {
                from = up[i - 1][from];
                diff -= step;
            }
        }

        if (from == to) return from;

        for (size_t i = up.size(); i > 0; i--) {
            if (up[i - 1][from] != up[i - 1][to]) {
                from = up[i - 1][from];
                to = up[i - 1][to];
            }
        }

        return up[0][from];
    }

    size_t GetDepth(size_t vertex) const { return depth[vertex]; }

private:
    void BuildTable(const std::vector<size_t> &parent) {
        size_t levels = 1;
        while ((size_t{1} << levels) <= parent.size()) levels++;
        up.resize(levels, std::vector<size_t>(parent.size()));
        up[0] = parent;

        for (size_t i = 1; i < levels; i++) {
            for (size_t vertex = 0; vertex < parent.size(); vertex++) {
                up[i][vertex] = up[i - 1][up[i - 1][vertex]];
            }
        }
    }

    std::vector<std::vector<size_t>> up;
    std::vector<size_t> depth;
};


Graph read_graph(std::istream &in, size_t vertex_count, size_t edge_count) {
    Graph graph(vertex_count);

    for (size_t i = 0; i < edge_count; i++) {
        size_t from = 0;
        size_t to = 0;
        in >> from >> to;
        graph.AddEdge(from - 1, to - 1);
    }

    return graph;
}


int main() {
    std::ifstream in("input.txt");
    std::ofstream out("output.txt");

    size_t vertex_count = 0;
    size_t edge_count = 0;
    size_t finish = 0;

    in >> vertex_count >> edge_count >> finish;
    finish--;

    Graph graph = read_graph(in, vertex_count, edge_count);

    BridgeTree bridge_tree = build_bridge_tree(graph);
    const auto &component = bridge_tree.labels;
    Lca lca(bridge_tree.tree, component[finish]);

    size_t query_count = 0;
    in >> query_count;

    for (size_t i = 0; i < query_count; i++) {
        size_t from = 0;
        size_t to = 0;

        in >> from >> to;
        size_t ancestor = lca.Find(component[from - 1], component[to - 1]);
        out << lca.GetDepth(ancestor) << "\n";
    }
}
