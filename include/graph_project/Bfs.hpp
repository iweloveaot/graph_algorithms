#pragma once

#include "graph_project/Graph.hpp"
#include "graph_project/ShortestPaths.hpp"

// Finds paths with the fewest edges.
template<class TWeight>
std::expected<ShortestPathsResult, CoreError> bfs(const Graph<TWeight>& graph, VertexId source);

#include "Bfs.tpp"
