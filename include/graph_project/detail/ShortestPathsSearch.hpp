#pragma once

#include "graph_project/ShortestPaths.hpp"

#include "graph_project/Graph.hpp"

// A search can update distances and predecessors through this shared interface.
class ShortestPathsSearch {
public:
    template<class TWeight>
    std::expected<void, CoreError> initialize(const Graph<TWeight>& graph, VertexId source, DistanceUnit unit);
    bool wasActive(VertexId vertex) const;
    Distance distance(VertexId vertex) const;
    void recordStep(VertexId vertex, Distance distance, VertexId previousVertex, EdgeId edge);
    ShortestPathsResult takeResult();

private:
    ShortestPathsResult result_;
};

#include "ShortestPathsSearch.tpp"
