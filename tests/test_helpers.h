#pragma once

#include "test_framework.h"
#include "graph_project/Graph.hpp"

#include <vector>

template<class T>
void assert_error(const std::expected<T, CoreError>& result, CoreError error) {
    ASSERT_FALSE(result.has_value());
    ASSERT_EQ(result.error(), error);
}

template<class TWeight>
void add_vertices(Graph<TWeight>& graph, VertexId count) {
    for (VertexId id = 1; id <= count; ++id) {
        ASSERT_EQ(graph.addVertex(), id);
    }
}

struct ReadVertexIds {
    std::vector<VertexId>& ids;
    void operator()(VertexId vertex) const {
        ids.push_back(vertex);
    }
};

struct ReadEdgeIds {
    std::vector<EdgeId>& ids;
    void operator()(const EdgeInfo<Weight>& edge) const {
        ids.push_back(edge.id);
    }
};

struct ReadIncidentIds {
    std::vector<EdgeId>& ids;
    void operator()(EdgeId edge, VertexId, Weight) const {
        ids.push_back(edge);
    }
};

std::vector<EdgeId> incident_ids(const Graph<Weight>& graph, VertexId vertex) {
    std::vector<EdgeId> ids;
    ASSERT_TRUE(graph.forEachIncidentEdge(vertex, ReadIncidentIds{ids}).has_value());
    return ids;
}
