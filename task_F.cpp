#include <algorithm>
#include <cstddef>
#include <fstream>
#include <utility>
#include <vector>


class Graph {
public:
    explicit Graph(size_t vertex_count) : edge_list(vertex_count) {}

    void add_edge(size_t from, size_t to) {
        size_t edge_index = input_edge_list.size();
        input_edge_list.emplace_back(from, to);
        edge_list[from].emplace_back(to, edge_index);
        edge_list[to].emplace_back(from, edge_index);
    }

    size_t vertex_count() const { return edge_list.size(); }

    const std::vector<std::pair<size_t, size_t>> &neighbors(size_t vertex) const {
        return edge_list[vertex];
    }

    const std::vector<std::pair<size_t, size_t>> &edges() const {
        return input_edge_list;
    }

private:
    std::vector<std::vector<std::pair<size_t, size_t>>> edge_list;
    std::vector<std::pair<size_t, size_t>> input_edge_list;
};


class DfsVisitor {
public:
    void discover_vertex(size_t) {}
    void tree_edge(size_t, size_t) {}
    void back_edge(size_t, size_t) {}
    void finish_edge(size_t, size_t, size_t) {}
};


template <class Visitor>
void dfs(const Graph &g, size_t vertex, size_t parent_edge, std::vector<bool> &used, Visitor &visitor) {
    used[vertex] = true;
    visitor.discover_vertex(vertex);

    for (auto [neighbor, edge_index] : g.neighbors(vertex)) {
        if (edge_index == parent_edge) continue;

        if (!used[neighbor]) {
            visitor.tree_edge(vertex, neighbor);
            dfs(g, neighbor, edge_index, used, visitor);
            visitor.finish_edge(vertex, neighbor, edge_index);
        } else {
            visitor.back_edge(vertex, neighbor);
        }
    }
}


class BridgeVisitor : public DfsVisitor {
public:
    explicit BridgeVisitor(size_t vertex_count) : tin(vertex_count), low(vertex_count) {}

    void discover_vertex(size_t vertex) {
        tin[vertex] = counter++;
        low[vertex] = tin[vertex];
    }

    void back_edge(size_t from, size_t to) {
        low[from] = std::min(low[from], tin[to]);
    }

    void finish_edge(size_t from, size_t to, size_t edge_index) {
        low[from] = std::min(low[from], low[to]);
        if (low[to] > tin[from]) bridges.push_back(edge_index);
    }

    const std::vector<size_t> &get_bridges() const { return bridges; }

private:
    size_t counter = 0;
    std::vector<size_t> tin;
    std::vector<size_t> low;
    std::vector<size_t> bridges;
};


std::vector<size_t> find_bridges(const Graph &g) {
    BridgeVisitor visitor(g.vertex_count());
    std::vector<bool> used(g.vertex_count(), false);

    for (size_t vertex = 0; vertex < g.vertex_count(); vertex++) {
        if (!used[vertex]) dfs(g, vertex, g.edges().size(), used, visitor);
    }

    return visitor.get_bridges();
}


class ComponentVisitor : public DfsVisitor {
public:
    explicit ComponentVisitor(size_t vertex_count) : components(vertex_count) {}

    void discover_vertex(size_t vertex) { components[vertex] = counter; }
    void finish_component() { counter++; }
    size_t component_count() const { return counter; }
    const std::vector<size_t> &get_components() const { return components; }

private:
    size_t counter = 0;
    std::vector<size_t> components;
};


ComponentVisitor find_components(const Graph &g, const std::vector<size_t> &bridges) {
    std::vector<bool> is_bridge(g.edges().size(), false);
    for (size_t edge_index : bridges) is_bridge[edge_index] = true;

    Graph new_g(g.vertex_count());
    for (size_t edge_index = 0; edge_index < g.edges().size(); edge_index++) {
        if (!is_bridge[edge_index]) {
            auto [from, to] = g.edges()[edge_index];
            new_g.add_edge(from, to);
        }
    }

    ComponentVisitor visitor(g.vertex_count());
    std::vector<bool> used(g.vertex_count(), false);
    for (size_t vertex = 0; vertex < g.vertex_count(); vertex++) {
        if (!used[vertex]) {
            dfs(new_g, vertex, new_g.edges().size(), used, visitor);
            visitor.finish_component();
        }
    }
    return visitor;
}


Graph build_bridge_tree(const Graph &g, const std::vector<size_t> &bridges, const ComponentVisitor &components) {
    Graph bridge_tree(components.component_count());
    const auto &component = components.get_components();
    for (size_t edge_index : bridges) {
        auto [from, to] = g.edges()[edge_index];
        bridge_tree.add_edge(component[from], component[to]);
    }
    return bridge_tree;
}


class TreeVisitor : public DfsVisitor {
public:
    explicit TreeVisitor(size_t vertex_count) : parent(vertex_count), depth(vertex_count, 0) {
        for (size_t vertex = 0; vertex < vertex_count; vertex++) parent[vertex] = vertex;
    }

    void tree_edge(size_t from, size_t to) {
        parent[to] = from;
        depth[to] = depth[from] + 1;
    }

    const std::vector<size_t> &get_parent() const { return parent; }
    const std::vector<size_t> &get_depth() const { return depth; }

private:
    std::vector<size_t> parent;
    std::vector<size_t> depth;
};


class Lca {
public:
    Lca(const Graph &g, size_t root) {
        TreeVisitor visitor(g.vertex_count());
        std::vector<bool> used(g.vertex_count(), false);
        dfs(g, root, g.edges().size(), used, visitor);
        depth = visitor.get_depth();
        build_table(visitor.get_parent());
    }

    size_t find(size_t from, size_t to) const {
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

    size_t get_depth(size_t vertex) const { return depth[vertex]; }

private:
    void build_table(const std::vector<size_t> &parent) {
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


int main() {
    std::ifstream in("input.txt");
    std::ofstream out("output.txt");

    size_t n = 0;
    size_t m = 0;
    in >> n >> m;

    size_t finish = 0;
    in >> finish;
    finish--;

    Graph graph1(n);
    for (size_t i = 0; i < m; i++) {
        size_t from = 0;
        size_t to = 0;
        in >> from >> to;
        graph1.add_edge(from - 1, to - 1);
    }

    std::vector<size_t> bridges = find_bridges(graph1);
    ComponentVisitor components = find_components(graph1, bridges);
    Graph bridge_tree = build_bridge_tree(graph1, bridges, components);
    const auto &component = components.get_components();
    Lca lca(bridge_tree, component[finish]);

    size_t q = 0;
    in >> q;
    while (q--) {
        size_t from = 0;
        size_t to = 0;
        in >> from >> to;
        size_t ancestor = lca.find(component[from - 1], component[to - 1]);
        out << lca.get_depth(ancestor) << "\n";
    }
}
