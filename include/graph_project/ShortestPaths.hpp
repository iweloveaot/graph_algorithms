#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>

#include "graph_project/DynamicArray.hpp"
#include "graph_project/Types.hpp"

class Graph;

enum class DistanceUnit { Edges, WeightSum };

struct PreviousStep {
    VertexId vertex = noVertex;
    EdgeId edge = noEdge;
};

struct Path {
    DynamicArray<VertexId> vertices;
    DynamicArray<EdgeId> edges;
    Distance distance = 0;
    DistanceUnit unit = DistanceUnit::Edges;
};

class ShortestPathsResult {
public:
    ShortestPathsResult(ShortestPathsResult&&) noexcept = default;
    ShortestPathsResult& operator=(ShortestPathsResult&&) noexcept = default;

    VertexId source() const;
    DistanceUnit unit() const;
    // An empty optional means an existing target is unreachable.
    std::expected<std::optional<Distance>, CoreError> distanceTo(VertexId target) const;
    std::expected<std::optional<Path>, CoreError> pathTo(VertexId target) const;

private:
    ShortestPathsResult() = default;
    friend std::expected<ShortestPathsResult, CoreError> bfs(const Graph& graph, VertexId source);
    friend std::expected<ShortestPathsResult, CoreError> dijkstra(const Graph& graph, VertexId source);

    std::expected<void, CoreError> initialize(const Graph& graph, VertexId source, DistanceUnit unit);
    bool wasActive(VertexId vertex) const;

    VertexId source_ = noVertex;
    DistanceUnit unit_ = DistanceUnit::Edges;
    std::size_t activeVertexCount_ = 0;
    DynamicArray<std::uint8_t> activeAtStart_;
    DynamicArray<Distance> distances_;
    DynamicArray<PreviousStep> previous_;
};

std::expected<ShortestPathsResult, CoreError> bfs(const Graph& graph, VertexId source);
std::expected<ShortestPathsResult, CoreError> dijkstra(const Graph& graph, VertexId source);
