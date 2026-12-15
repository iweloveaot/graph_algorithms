#include "graph_project/ShortestPaths.hpp"

#include <algorithm>
#include <utility>

VertexId ShortestPathsResult::source() const
{
    return source_;
}

DistanceUnit ShortestPathsResult::unit() const
{
    return unit_;
}

bool ShortestPathsResult::wasActive(VertexId vertex) const
{
    return vertex != noVertex && vertex < activeAtStart_.size() && activeAtStart_[vertex] != 0;
}

std::expected<std::optional<Distance>, CoreError> ShortestPathsResult::distanceTo(VertexId target) const
{
    if (!wasActive(target)) {
        return std::unexpected(CoreError::InvalidVertex);
    }
    const Distance distance = distances_[target];
    if (distance == unreachable) {
        return std::optional<Distance>{};
    }
    return std::optional<Distance>{distance};
}

std::expected<std::optional<Path>, CoreError> ShortestPathsResult::pathTo(VertexId target) const
{
    if (!wasActive(target)) {
        return std::unexpected(CoreError::InvalidVertex);
    }
    if (distances_[target] == unreachable) {
        return std::optional<Path>{};
    }

    Path path;
    path.distance = distances_[target];
    path.unit = unit_;

    VertexId current = target;
    while (true) {
        if (path.vertices.size() >= activeVertexCount_) {
            return std::unexpected(CoreError::InvalidPath);
        }
        const auto vertexAdded = path.vertices.pushBack(current);
        if (!vertexAdded) {
            return std::unexpected(vertexAdded.error());
        }
        if (current == source_) {
            break;
        }

        const PreviousStep step = previous_[current];
        if (!wasActive(step.vertex) || step.edge == noEdge) {
            return std::unexpected(CoreError::InvalidPath);
        }
        const auto edgeAdded = path.edges.pushBack(step.edge);
        if (!edgeAdded) {
            return std::unexpected(edgeAdded.error());
        }
        current = step.vertex;
    }

    if (!path.edges.empty()) {
        std::reverse(path.vertices.data(), path.vertices.data() + path.vertices.size());
        std::reverse(path.edges.data(), path.edges.data() + path.edges.size());
    }
    return std::optional<Path>{std::move(path)};
}
