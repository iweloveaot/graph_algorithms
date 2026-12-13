#include "graph_project/ShortestPaths.hpp"

#include <algorithm>
#include <new>
#include <utility>

#include "graph_project/Graph.hpp"
#include "graph_project/VertexQueue.hpp"
#include "DijkstraFrontier.hpp"

struct RecordPathVertex {
    DynamicArray<std::uint8_t>& active;

    void operator()(VertexId vertex) const
    {
        active[vertex] = 1;
    }
};

struct DiscoverBfsNeighbor {
    VertexId current;
    VertexQueue& queue;
    DynamicArray<Distance>& distances;
    DynamicArray<PreviousStep>& previous;
    std::expected<void, CoreError> status{};

    void operator()(EdgeId edge, VertexId neighbor, Weight)
    {
        if (!status || distances[neighbor] != unreachable) {
            return;
        }

        distances[neighbor] = distances[current] + 1;
        previous[neighbor] = PreviousStep{current, edge};
        status = queue.push(neighbor);
    }
};

struct UpdateDijkstraNeighbor {
    FrontierKey current;
    DijkstraFrontier& frontier;
    const DynamicArray<std::uint8_t>& settled;
    DynamicArray<Distance>& distances;
    DynamicArray<PreviousStep>& previous;
    std::expected<void, CoreError> status{};

    void operator()(EdgeId edge, VertexId neighbor, Weight weight)
    {
        if (!status || settled[neighbor] != 0) {
            return;
        }

        // The vertex ID and edge weight limits keep finite sums within Distance.
        const Distance candidate = current.distance + static_cast<Distance>(weight);
        const Distance oldDistance = distances[neighbor];
        if (candidate >= oldDistance) {
            return;
        }

        const FrontierKey newKey{candidate, neighbor};
        if (oldDistance == unreachable) {
            frontier.insert(newKey);
        } else {
            status = frontier.replace(FrontierKey{oldDistance, neighbor}, newKey);
            if (!status) {
                return;
            }
        }

        distances[neighbor] = candidate;
        previous[neighbor] = PreviousStep{current.vertex, edge};
    }
};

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

std::expected<void, CoreError> ShortestPathsResult::initialize(const Graph& graph, VertexId source, DistanceUnit unit)
{
    if (!graph.hasVertex(source)) {
        return std::unexpected(CoreError::InvalidVertex);
    }

    const std::size_t slots = graph.vertexSlotCount();
    const auto activeReady = activeAtStart_.resize(slots);
    if (!activeReady) {
        return activeReady;
    }
    const auto distancesReady = distances_.resize(slots, unreachable);
    if (!distancesReady) {
        return distancesReady;
    }
    const auto previousReady = previous_.resize(slots);
    if (!previousReady) {
        return previousReady;
    }

    graph.forEachVertex(RecordPathVertex{activeAtStart_});
    source_ = source;
    unit_ = unit;
    activeVertexCount_ = graph.vertexCount();
    distances_[source] = 0;
    return {};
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

std::expected<ShortestPathsResult, CoreError> bfs(const Graph& graph, VertexId source)
{
    ShortestPathsResult result;
    const auto initialized = result.initialize(graph, source, DistanceUnit::Edges);
    if (!initialized) {
        return std::unexpected(initialized.error());
    }

    VertexQueue queue;
    const auto reserved = queue.reserve(graph.vertexCount());
    if (!reserved) {
        return std::unexpected(reserved.error());
    }
    const auto enqueued = queue.push(source);
    if (!enqueued) {
        return std::unexpected(enqueued.error());
    }

    while (true) {
        const auto current = queue.tryPop();
        if (!current) {
            break;
        }

        DiscoverBfsNeighbor discover{*current, queue, result.distances_, result.previous_};
        const auto visited = graph.forEachIncidentEdge(*current, discover);
        if (!visited) {
            return std::unexpected(visited.error());
        }
        if (!discover.status) {
            return std::unexpected(discover.status.error());
        }
    }

    return result;
}

std::expected<ShortestPathsResult, CoreError> dijkstra(const Graph& graph, VertexId source)
{
    ShortestPathsResult result;
    const auto initialized = result.initialize(graph, source, DistanceUnit::WeightSum);
    if (!initialized) {
        return std::unexpected(initialized.error());
    }

    DynamicArray<std::uint8_t> settled;
    const auto settledReady = settled.resize(graph.vertexSlotCount());
    if (!settledReady) {
        return std::unexpected(settledReady.error());
    }

    try {
        DijkstraFrontier frontier;
        frontier.insert(FrontierKey{0, source});

        while (true) {
            const auto popped = frontier.tryPopMin();
            if (!popped) {
                return std::unexpected(popped.error());
            }
            const std::optional<FrontierKey>& minimum = *popped;
            if (!minimum) {
                break;
            }

            const FrontierKey current = *minimum;
            if (!result.wasActive(current.vertex) || settled[current.vertex] != 0 ||
                result.distances_[current.vertex] != current.distance) {
                return std::unexpected(CoreError::InvalidFrontier);
            }
            settled[current.vertex] = 1;

            UpdateDijkstraNeighbor update{current, frontier, settled, result.distances_, result.previous_};
            const auto visited = graph.forEachIncidentEdge(current.vertex, update);
            if (!visited) {
                return std::unexpected(visited.error());
            }
            if (!update.status) {
                return std::unexpected(update.status.error());
            }
        }
    } catch (const std::bad_alloc&) {
        // The original tree reports allocation failure with an exception.
        return std::unexpected(CoreError::OutOfMemory);
    }

    return result;
}
