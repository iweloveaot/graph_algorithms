#include "graph_project/VertexQueue.hpp"
#include "graph_project/detail/ShortestPathsSearch.hpp"

struct DiscoverBfsNeighbor {
    VertexId current;
    VertexQueue& queue;
    ShortestPathsSearch& search;
    std::expected<void, CoreError> status{};

    template<class TWeight>
    void operator()(EdgeId edge, VertexId neighbor, const TWeight&)
    {
        if (!status || search.distance(neighbor) != unreachable) {
            return;
        }

        search.recordStep(neighbor, search.distance(current) + 1, current, edge);
        status = queue.push(neighbor);
    }
};

template<class TWeight>
std::expected<ShortestPathsResult, CoreError> bfs(const Graph<TWeight>& graph, VertexId source)
{
    ShortestPathsSearch search;
    const auto initialized = search.initialize(graph, source, DistanceUnit::Edges);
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

        DiscoverBfsNeighbor discover{*current, queue, search};
        const auto visited = graph.forEachIncidentEdge(*current, discover);
        if (!visited) {
            return std::unexpected(visited.error());
        }
        if (!discover.status) {
            return std::unexpected(discover.status.error());
        }
    }

    return search.takeResult();
}
