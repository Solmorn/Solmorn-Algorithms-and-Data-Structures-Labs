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
    virtual void finish_tree() {}
    virtual ~DfsVisitor() = default;
};


struct DfsFrame {
    size_t vertex;
    size_t next_neighbor;
};


void dfs(const Graph &graph, const std::vector<size_t> &order, DfsVisitor &visitor) {
    std::vector<bool> used(graph.vertex_count(), false);
    std::vector<DfsFrame> stack(graph.vertex_count());

    for (size_t start : order) {
        if (used[start]) {
            continue;
        }

        size_t stack_size = 1;
        stack[0] = {start, 0};
        used[start] = true;
        visitor.discover_vertex(start);

        while (stack_size > 0) {
            DfsFrame &frame = stack[stack_size - 1];
            const std::vector<size_t> &neighbors = graph.neighbors(frame.vertex);

            if (frame.next_neighbor == neighbors.size()) {
                visitor.finish_vertex(frame.vertex);
                stack_size--;
                continue;
            }

            size_t neighbor = neighbors[frame.next_neighbor++];

            if (!used[neighbor]) {
                used[neighbor] = true;
                visitor.discover_vertex(neighbor);
                stack[stack_size++] = {neighbor, 0};
            }
        }

        visitor.finish_tree();
    }
}


class OrderVisitor : public DfsVisitor {
public:
    explicit OrderVisitor(size_t vertex_count) :
        order(vertex_count), next_position(vertex_count) {}

    void finish_vertex(size_t vertex) override {
        order[--next_position] = vertex;
    }

    const std::vector<size_t> &result() const {
        return order;
    }

private:
    std::vector<size_t> order;
    size_t next_position;
};


struct Components {
    std::vector<size_t> labels;
    size_t count = 0;
};


class ComponentVisitor : public DfsVisitor {
public:
    explicit ComponentVisitor(size_t vertex_count) :
        components{std::vector<size_t>(vertex_count), 0} {}

    void discover_vertex(size_t vertex) override {
        components.labels[vertex] = components.count;
    }

    void finish_tree() override {
        components.count++;
    }

    const Components &result() const {
        return components;
    }

private:
    Components components;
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


Components find_components(const Graph &graph) {
    std::vector<size_t> order(graph.vertex_count());

    for (size_t vertex = 0; vertex < graph.vertex_count(); vertex++) {
        order[vertex] = vertex;
    }

    OrderVisitor order_visitor(graph.vertex_count());
    dfs(graph, order, order_visitor);

    Graph reversed = reverse_graph(graph);
    ComponentVisitor component_visitor(graph.vertex_count());
    dfs(reversed, order_visitor.result(), component_visitor);

    return component_visitor.result();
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
