#include <new>

#include "graph_project/detail/DijkstraFrontier.hpp"
#include "graph_project/detail/ShortestPathsSearch.hpp"

struct CheckDijkstraWeight {
    bool valid = true;

    template<std::integral TWeight>
    void operator()(const EdgeInfo<TWeight>& edge)
    {
        if constexpr (std::signed_integral<TWeight>) {
            if (edge.weight < 0) {
                valid = false;
            }
        }
    }
};

struct CheckDijkstraOverflow {
    const ShortestPathsSearch& search;
    const DynamicArray<std::uint8_t>& overflow;
    bool found = false;

    void operator()(VertexId vertex)
    {
        if (overflow[vertex] != 0 && search.distance(vertex) == unreachable) {
            found = true;
        }
    }
};

struct UpdateDijkstraNeighbor {
    FrontierKey current;
    DijkstraFrontier& frontier;
    const DynamicArray<std::uint8_t>& settled;
    ShortestPathsSearch& search;
    DynamicArray<std::uint8_t>& overflow;
    std::expected<void, CoreError> status{};

    template<std::integral TWeight>
    void operator()(EdgeId edge, VertexId neighbor, const TWeight& weight)
    {
        if (!status || settled[neighbor] != 0) {
            return;
        }

        const Distance stepWeight = static_cast<Distance>(weight);
        // The largest value is reserved for unreachable vertices.
        if (stepWeight >= unreachable - current.distance) {
            overflow[neighbor] = 1;
            return;
        }
        const Distance candidate = current.distance + stepWeight;
        const Distance oldDistance = search.distance(neighbor);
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

        search.recordStep(neighbor, candidate, current.vertex, edge);
    }
};

template<std::integral TWeight>
std::expected<ShortestPathsResult, CoreError> dijkstra(const Graph<TWeight>& graph, VertexId source)
{
    ShortestPathsSearch search;
    const auto initialized = search.initialize(graph, source, DistanceUnit::WeightSum);
    if (!initialized) {
        return std::unexpected(initialized.error());
    }

    CheckDijkstraWeight weights;
    graph.forEachEdge(weights);
    if (!weights.valid) {
        return std::unexpected(CoreError::InvalidWeight);
    }

    DynamicArray<std::uint8_t> overflow;
    const auto overflowReady = overflow.resize(graph.vertexSlotCount());
    if (!overflowReady) {
        return std::unexpected(overflowReady.error());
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
            if (!search.wasActive(current.vertex) || settled[current.vertex] != 0 ||
                search.distance(current.vertex) != current.distance) {
                return std::unexpected(CoreError::InvalidFrontier);
            }
            settled[current.vertex] = 1;

            UpdateDijkstraNeighbor update{current, frontier, settled, search, overflow};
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

    CheckDijkstraOverflow overflowCheck{search, overflow};
    graph.forEachVertex(overflowCheck);
    if (overflowCheck.found) {
        return std::unexpected(CoreError::CapacityExceeded);
    }
    return search.takeResult();
}
