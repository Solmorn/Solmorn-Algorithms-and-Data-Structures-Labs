#include <cstddef>
#include <iostream>
#include <vector>


class Graph {
public:
    explicit Graph(size_t vertex_count) : edge_list(vertex_count) {}

    void add_edge(size_t from, size_t to) {
        edge_list[from].push_back(to);
    }

    size_t vertex_count() const {
        return edge_list.size();
    }

    const std::vector<size_t> &neighbors(size_t vertex) const {
        return edge_list[vertex];
    }

private:
    std::vector<std::vector<size_t>> edge_list;
};


class DfsVisitor {
public:
    virtual void discover_vertex(size_t) {}
    virtual void finish_vertex(size_t) {}
    virtual ~DfsVisitor() = default;
};


class Dfs {
public:
    explicit Dfs(const Graph &graph) :
        graph(graph), used(graph.vertex_count(), false) {}

    bool visited(size_t vertex) const {
        return used[vertex];
    }

    void visit(size_t vertex, DfsVisitor &visitor) {
        used[vertex] = true;
        visitor.discover_vertex(vertex);

        for (size_t neighbor : graph.neighbors(vertex)) {
            if (!used[neighbor]) {
                visit(neighbor, visitor);
            }
        }

        visitor.finish_vertex(vertex);
    }

private:
    const Graph &graph;
    std::vector<bool> used;
};


class OrderVisitor : public DfsVisitor {
public:
    void finish_vertex(size_t vertex) override {
        order.push_back(vertex);
    }

    const std::vector<size_t> &result() const {
        return order;
    }

private:
    std::vector<size_t> order;
};


class ComponentVisitor : public DfsVisitor {
public:
    ComponentVisitor(std::vector<size_t> &components, size_t component) :
        components(components), component(component) {}

    void discover_vertex(size_t vertex) override {
        components[vertex] = component;
    }

private:
    std::vector<size_t> &components;
    size_t component;
};


Graph reverse_graph(const Graph &graph) {
    Graph reversed(graph.vertex_count());

    for (size_t from = 0; from < graph.vertex_count(); from++) {
        for (size_t to : graph.neighbors(from)) {
            reversed.add_edge(to, from);
        }
    }

    return reversed;
}


struct Components {
    std::vector<size_t> labels;
    size_t count = 0;
};


Components find_components(const Graph &graph) {
    Dfs dfs(graph);
    OrderVisitor visitor;

    for (size_t vertex = 0; vertex < graph.vertex_count(); vertex++) {
        if (!dfs.visited(vertex)) {
            dfs.visit(vertex, visitor);
        }
    }

    Graph reversed = reverse_graph(graph);
    Dfs reverse_dfs(reversed);
    Components result{std::vector<size_t>(graph.vertex_count()), 0};
    const std::vector<size_t> &order = visitor.result();

    for (size_t i = order.size(); i > 0; i--) {
        size_t vertex = order[i - 1];

        if (!reverse_dfs.visited(vertex)) {
            ComponentVisitor component_visitor(result.labels, result.count);
            reverse_dfs.visit(vertex, component_visitor);
            result.count++;
        }
    }

    return result;
}


int main() {
    size_t vertex_count = 0;
    size_t edge_count = 0;

    std::cin >> vertex_count >> edge_count;

    Graph graph(vertex_count);

    for (size_t i = 0; i < edge_count; i++) {
        size_t from, to;
        std::cin >> from >> to;
        graph.add_edge(from - 1, to - 1);
    }

    Components result = find_components(graph);

    std::cout << result.count << "\n";

    for (size_t component : result.labels) {
        std::cout << component + 1 << " ";
    }
}
