#pragma once

#include <concepts>

#include "graph_project/Graph.hpp"
#include "graph_project/ShortestPaths.hpp"

// Finds paths with the lowest total weight.
template<std::integral TWeight>
std::expected<ShortestPathsResult, CoreError> dijkstra(const Graph<TWeight>& graph, VertexId source);

#include "Dijkstra.tpp"
